"""Save one ESP-IDF monitor stream and its experiment metadata."""

import argparse
import csv
from datetime import datetime
from pathlib import Path
import re
import subprocess
import sys


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("run_id", help="Unique name, such as real_001")
    parser.add_argument("--mode", choices=["real", "mock"], required=True)
    parser.add_argument("--mic-spacing-cm", type=float)
    parser.add_argument("--speaker-distance-cm", type=float)
    parser.add_argument("--notes", default="")
    parser.add_argument("--output-dir", type=Path, default=Path("data/raw"))
    args = parser.parse_args()

    if not re.fullmatch(r"[A-Za-z0-9][A-Za-z0-9_-]*", args.run_id):
        parser.error("run_id must contain only letters, digits, underscores or hyphens")
    if sys.stdin.isatty():
        parser.error("pipe the ESP-IDF monitor output into this command")

    started_at = datetime.now().astimezone().isoformat(timespec="seconds")
    repo = Path(__file__).resolve().parents[1]
    commit = subprocess.check_output(
        ["git", "rev-parse", "HEAD"], cwd=repo, text=True
    ).strip()
    prefix = args.output_dir / args.run_id
    prefix.parent.mkdir(parents=True, exist_ok=True)
    log_path = prefix.with_suffix(".log")
    metadata_path = prefix.with_suffix(".csv")
    if metadata_path.exists():
        parser.error(f"run already exists: {metadata_path}")
    fields = {
        "run_id": args.run_id,
        "started_at": started_at,
        "checkout_commit": commit,
        "mode": args.mode,
        "mic_spacing_cm": args.mic_spacing_cm,
        "speaker_distance_cm": args.speaker_distance_cm,
        "notes": args.notes,
    }
    try:
        with log_path.open("xb") as log:
            with metadata_path.open("x", newline="", encoding="utf-8") as metadata:
                writer = csv.DictWriter(metadata, fieldnames=list(fields))
                writer.writeheader()
                writer.writerow(fields)

            for line in sys.stdin.buffer:
                log.write(line)
                log.flush()
                sys.stdout.buffer.write(line)
                sys.stdout.buffer.flush()
    except FileExistsError as exc:
        parser.error(f"run already exists: {exc.filename}")


if __name__ == "__main__":
    main()
