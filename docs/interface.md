# Audio/DSP 및 Haptic 인터페이스

대상 보드는 ESP32-S3이며 ESP-IDF v6.0.2를 사용한다.

## 1. 배선

| INMP441 핀 | 왼쪽 마이크 | 오른쪽 마이크 |
|---|---|---|
| VDD | 3V3 | 3V3 |
| GND | GND | GND |
| SCK / BCLK | GPIO 7 | GPIO 7 |
| WS | GPIO 8 | GPIO 8 |
| SD | GPIO 6 | GPIO 6 |
| L/R | GND | 3V3 |

두 마이크의 SD와 ESP32-S3의 GPIO 6을 같은 지점에 연결한다. 모듈에 SD 풀다운이 없다면 그 공통 지점과 GND 사이에 100 kΩ 저항 하나를 연결한다. [INMP441 데이터시트의 스테레오 배선도](https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf#page=11)

| 신호 | 기본 GPIO | 연결 대상 |
|---|---:|---|
| 왼쪽 모터 PWM | 4 | 왼쪽 모터 드라이버 입력 |
| 오른쪽 모터 PWM | 5 | 오른쪽 모터 드라이버 입력 |
| 실험 라벨 버튼 | 0 | ESP32-S3 보드의 BOOT 버튼(GPIO 0에 연결된 경우) |

모터 전원은 드라이버와 모터 사양에 맞추고, 드라이버와 ESP32-S3의 GND를 공유한다. 마이크 핀은 [audio_capture.c](../components/audio_capture/audio_capture.c)에서 지정한다. 모터와 버튼 핀은 `idf.py menuconfig`의 **Directional Haptic** 메뉴에서 설정한다.

## 2. Audio/DSP

| 항목 | 설정값 |
|---|---|
| 샘플링 주파수 | 48,000 Hz |
| 프레임 길이 | 채널당 1,024 샘플, 약 21.33 ms |
| I2S | Philips 스테레오, 채널당 32비트 슬롯, signed 24비트 PCM |
| 마이크 간격 | 10 cm 기준 |
| GCC-PHAT | FFT 2,048, 최대 lag ±14 샘플 |
| VAD RMS 임계값 | 0.003 |
| DOA 최소 peak | 0.15 |

GCC-PHAT 피크 주변 세 값을 보간해 소수 샘플 단위의 lag를 추정한다. 유효한 추정에서 lag가 0.30보다 크면 `DIR_LEFT`, -0.30보다 작으면 `DIR_RIGHT`, 그 사이면 중앙 후보다. 0.30은 좁은 마이크 간격을 위한 실험용 초기값이다. 중앙 후보에서 한 채널의 RMS가 반대쪽의 1.4배 이상이면 큰 쪽으로 판정하고, 그 외에는 `DIR_CENTER`를 유지한다. 무음이거나 추정이 유효하지 않으면 `DIR_UNKNOWN`을 반환한다. 디버그 로그의 `RMS fallback: 1`은 RMS로 방향을 보정한 경우다.

[audio_dsp.h](../components/audio_dsp/include/audio_dsp.h)의 `audio_dsp_init()`을 시작 시 한 번 호출한다. 이후 한 태스크에서 `audio_dsp_read(&result)`를 반복 호출해 한 프레임씩 처리한다. 성공한 호출은 무음 프레임도 큐로 전달하며, 수신 오류는 로그에 남긴다.

## 3. 방향 결과와 진동

[audio DSP 태스크](../main/app_main.c)는 [direction_result_t](../components/common/include/direction_types.h)를 FreeRTOS 방향 큐에 넣고, 방향 태스크가 꺼내 [방향 필터](../components/direction_filter/direction_filter.c)에 전달한다.

| 필드 | 의미 |
|---|---|
| `timestamp_ms` | 부팅 후 방향 결과가 생성된 시각(ms) |
| `direction` | `DIR_LEFT`, `DIR_CENTER`, `DIR_RIGHT`, `DIR_UNKNOWN` |
| `confidence` | 0~1 범위의 GCC-PHAT peak 기반 지표 |

필터는 기본 500 ms 구간에서 신뢰도 0.30 이상인 방향을 집계한다. 유효 표가 두 개 이상이고 한 방향이 과반을 차지하면 그 방향을 확정한다. 첫 방향이 확정되거나 확정 방향이 바뀔 때 진동을 요청한다. 유효한 입력이 3초 넘게 없으면 확정 방향을 초기화한다.

| 확정 방향 | 진동 이벤트 | 모터 |
|---|---|---|
| 왼쪽 | `VIB_LEFT` | 왼쪽 |
| 중앙 | `VIB_BOTH` | 양쪽 |
| 오른쪽 | `VIB_RIGHT` | 오른쪽 |

[햅틱 태스크](../components/haptic/haptic.c)는 LEDC PWM 5 kHz로 모터를 구동한다. 펄스 길이는 기본 200 ms, 다음 펄스까지 쉬는 시간은 100 ms, 듀티는 100%다. 진동 요청이 대기 중이면 새 요청이 이전 대기 요청을 덮어쓴다. 펄스 길이, 간격, 듀티는 **Directional Haptic** 메뉴에서 조정한다.

## 4. 보드에서 확인할 동작

- **모의 입력 모드**에서는 `Use mock direction source`를 켜고 빌드한다. 모니터에 표시되는 방향과 왼쪽·양쪽·오른쪽 모터 동작이 일치하는지 확인한다.
- **실제 마이크 모드**에서는 모의 입력을 끄고 빌드한다. 왼쪽, 정면, 오른쪽에서 차례로 소리를 내고 원시 방향, 확정 방향, 모터 출력을 비교한다.
- 실제 마이크 모드에서 라벨 버튼을 누를 때마다 왼쪽 → 중앙 → 오른쪽 → 무음 순으로 실험 기준 방향이 기록된다.

| 로그 | CSV 형식 |
|---|---|
| 방향 | `D,시각_ms,원시방향,신뢰도,확정방향,진동이벤트` |
| 햅틱 | `H,시각_ms,진동이벤트,지연_us` |
| 실험 라벨 | `T,시각_ms,기준방향` |

햅틱 로그의 지연은 방향 태스크가 큐에서 결과를 꺼낸 시점부터 햅틱 태스크가 PWM 출력을 갱신한 직후까지다. 실제 진동이 시작되는 시각과 마이크 입력부터의 전체 지연은 보드 실험에서 따로 측정한다.

## 5. 실험 로그 저장과 분석

ESP-IDF 환경을 활성화한 터미널에서 아래 명령으로 기록하고, 실험이 끝나면 `Ctrl+]`로 모니터를 닫는다. 기본 포트는 `ESPPORT` 환경 변수 또는 `/dev/ttyUSB0`이다. 다른 포트를 쓰면 실행 이름 뒤에 지정한다.

```sh
bash experiments/run.sh record real_001
bash experiments/run.sh analyze real_001
```

포트와 실험 조건을 함께 지정할 수도 있다.

```sh
bash experiments/run.sh record real_002 /dev/ttyACM0 \
    --mic-spacing-cm 10 --speaker-distance-cm 100 --notes "조용한 실내"
```

`data/raw/real_001.log`에 모니터 출력이 저장되고, 같은 이름의 `.csv`에 실험 조건과 현재 소스 커밋이 기록된다. 기본 기록 모드는 실제 마이크이며, 모의 입력을 사용한 실험은 `--mode mock`을 붙인다. 반복 실험에는 새 실행 이름을 사용한다.

```sh
python3 experiments/analyze_latency.py data/raw/real_001.log \
  --windows 0 200 500 800 \
  --csv data/processed/real_001_summary.csv \
  --haptic-csv data/processed/real_001_haptic.csv
```

요약 CSV는 방향 로그에 안정화 시간을 바꿔 적용하고 실험 라벨과 비교한 감지율, 오진동 수, 평균 지연을 담는다. 햅틱 CSV는 보드가 기록한 PWM 출력 이벤트와 지연을 이벤트별로 담는다.
