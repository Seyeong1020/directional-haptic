#!/usr/bin/env python3
"""B 담당: 안정화 시간별 지연·오진동 분석.

입력: ESP32 시리얼 로그 (D/H/T 줄만 사용, 나머지 ESP_LOG 줄은 무시)
  D,ts,raw,conf,stable,event   방향 처리 결과 (raw 입력으로 필터를 오프라인 재생)
  H,ts,event,latency_us        진동 시작 (장치 내부 지연)
  T,ts,direction               정답 변화 시점 (mock이 자동 기록 / 실험에서는 버튼 입력)

사용: python analyze_latency.py log.txt --windows 0 200 500 800 [--plot] [--csv out.csv]

필터는 components/direction_filter/direction_filter.c 와 동일하게 구현되어 있다.
알고리즘을 바꾸면 양쪽을 같이 수정할 것.
"""
import argparse
import csv
from collections import deque
from pathlib import Path
import re
from statistics import mean

EXPECT = {"LEFT": "VIB_LEFT", "RIGHT": "VIB_RIGHT", "CENTER": "VIB_BOTH"}
ANSI_ESCAPE = re.compile(r"\x1b\[[0-?]*[ -/]*[@-~]")


class Filter:
    def __init__(self, window_ms, min_votes, min_conf, silence_ms):
        self.window = window_ms
        self.min_votes = 1 if (window_ms == 0 or min_votes == 0) else min_votes
        self.min_conf = min_conf
        self.silence = silence_ms
        self.buf = deque()
        self.confirmed = "UNKNOWN"
        self.last_valid = None

    def update(self, ts, raw, conf):
        while self.buf and ts - self.buf[0][0] > self.window:
            self.buf.popleft()
        if (self.confirmed != "UNKNOWN" and self.last_valid is not None
                and ts - self.last_valid > self.silence):
            self.confirmed = "UNKNOWN"
        d = "UNKNOWN" if conf < self.min_conf else raw
        self.buf.append((ts, d))
        if d != "UNKNOWN":
            self.last_valid = ts
        winner = self._vote()
        event = "NONE"
        if winner != "UNKNOWN" and winner != self.confirmed:
            self.confirmed = winner
            event = EXPECT[winner]
        return self.confirmed, event

    def _vote(self):
        counts = {}
        for _, d in self.buf:
            if d != "UNKNOWN":
                counts[d] = counts.get(d, 0) + 1
        valid = sum(counts.values())
        if not counts:
            return "UNKNOWN"
        best, bc = max(counts.items(), key=lambda kv: kv[1])
        if valid < self.min_votes or bc * 2 <= valid:
            return "UNKNOWN"
        return best


def parse(path):
    D, T, H = [], [], []
    with open(path, errors="ignore") as fh:
        for line in fh:
            p = ANSI_ESCAPE.sub("", line).strip().split(",")
            try:
                if p[0] == "D" and len(p) == 6:
                    D.append((int(p[1]), p[2], float(p[3])))
                elif p[0] == "T" and len(p) == 3:
                    T.append((int(p[1]), p[2]))
                elif p[0] == "H" and len(p) == 4:
                    H.append((int(p[1]), p[2], int(p[3])))
            except ValueError:
                continue
    return D, sorted(T), H


def evaluate(events, truth, max_delay):
    """정답 구간마다 '첫 번째 올바른 진동'을 성공으로, 그 외 모든 진동을 오진동으로 센다."""
    changes = detected = 0
    delays = []
    used = set()
    for i, (t0, d) in enumerate(truth):
        t1 = truth[i + 1][0] if i + 1 < len(truth) else float("inf")
        if d not in EXPECT:
            continue
        changes += 1
        for j, (te, ev) in enumerate(events):
            if t0 <= te < t1 and ev == EXPECT[d] and te - t0 <= max_delay:
                detected += 1
                delays.append(te - t0)
                used.add(j)
                break
    false_vib = len(events) - len(used)
    return changes, detected, false_vib, delays


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("log", type=Path)
    ap.add_argument("--windows", type=int, nargs="+", default=[0, 200, 500, 800])
    ap.add_argument("--min-votes", type=int, default=2)
    ap.add_argument("--min-conf", type=float, default=0.3)
    ap.add_argument("--silence", type=int, default=3000)
    ap.add_argument("--max-delay", type=int, default=2000, help="이 시간 안의 진동만 감지 성공으로 인정 [ms]")
    ap.add_argument("--plot", action="store_true")
    ap.add_argument("--csv", type=Path)
    ap.add_argument("--haptic-csv", type=Path, help="Export recorded PWM events and their latency")
    a = ap.parse_args()

    paths = [path.resolve() for path in (a.log, a.csv, a.haptic_csv) if path is not None]
    if len(paths) != len(set(paths)):
        ap.error("input log and output CSV files must use different paths")

    D, T, H = parse(a.log)
    if a.haptic_csv:
        a.haptic_csv.parent.mkdir(parents=True, exist_ok=True)
        with a.haptic_csv.open("w", newline="", encoding="utf-8") as fh:
            wr = csv.writer(fh)
            wr.writerow(["timestamp_ms", "event", "latency_us"])
            wr.writerows(H)
    if not D or not T:
        if a.haptic_csv and not (a.csv or a.plot):
            return
        raise SystemExit("D 또는 T 로그가 없습니다.")

    rows = []
    print(f"{'window':>7} {'changes':>8} {'detected':>9} {'rate':>7} {'false_vib':>10} {'mean_delay_ms':>14}")
    for w in a.windows:
        f = Filter(w, a.min_votes, a.min_conf, a.silence)
        events = []
        for ts, raw, conf in D:
            _, ev = f.update(ts, raw, conf)
            if ev != "NONE":
                events.append((ts, ev))
        ch, det, fv, delays = evaluate(events, T, a.max_delay)
        rate = det / ch if ch else 0.0
        md = mean(delays) if delays else float("nan")
        rows.append((w, ch, det, rate, fv, md))
        print(f"{w:>7} {ch:>8} {det:>9} {rate:>7.1%} {fv:>10} {md:>14.0f}")

    if H:
        latencies = [latency for _, _, latency in H]
        print(f"\n장치 내부 지연(방향 입력 처리 -> 모터 ON): mean {mean(latencies)/1000:.2f} ms, max {max(latencies)/1000:.2f} ms (n={len(latencies)})")
    print("※ mean_delay_ms = 정답 변화 시각 -> 진동 이벤트 확정 시각. 모터 구동 시간은 별도(H 로그).")

    if a.csv:
        a.csv.parent.mkdir(parents=True, exist_ok=True)
        with a.csv.open("w", newline="", encoding="utf-8") as fh:
            wr = csv.writer(fh)
            wr.writerow(["window_ms", "changes", "detected", "rate", "false_vib", "mean_delay_ms"])
            wr.writerows(rows)

    if a.plot:
        import matplotlib
        matplotlib.use("Agg")          # 창 없이 파일로만 저장
        import matplotlib.pyplot as plt
        ws = [str(r[0]) for r in rows]
        fig, ax = plt.subplots(1, 2, figsize=(9, 3.5))
        ax[0].bar(ws, [r[4] for r in rows]); ax[0].set_title("False vibrations"); ax[0].set_xlabel("window [ms]")
        ax[1].bar(ws, [r[5] for r in rows]); ax[1].set_title("Mean delay [ms]"); ax[1].set_xlabel("window [ms]")
        plt.tight_layout(); plt.savefig("latency_analysis.png", dpi=150); print("saved latency_analysis.png")


if __name__ == "__main__":
    main()
