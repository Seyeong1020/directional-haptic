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

두 마이크의 SCK, WS, SD는 각각 같은 ESP32-S3 핀을 공유한다. 각 모듈의 L/R 연결로 왼쪽과 오른쪽 채널을 선택한다. 모듈에 SD 풀다운이 없다면 공용 SD와 GND 사이에 100 kΩ 저항 하나를 연결한다. `real_002`에서는 두 마이크의 수음 구멍 중심 사이를 약 8 cm로 배치했다. [INMP441 데이터시트의 스테레오 배선도](https://invensense.tdk.com/wp-content/uploads/2015/02/INMP441.pdf#page=11)

| 신호 | 기본 GPIO | 연결 대상 |
|---|---:|---|
| 왼쪽 모터 PWM | 4 | 왼쪽 모터 드라이버 입력 |
| 오른쪽 모터 PWM | 5 | 오른쪽 모터 드라이버 입력 |
| 실험 라벨 버튼 | 0 | GPIO 0에 연결된 보드의 BOOT 버튼 |

모터는 드라이버 출력에 연결한다. 모터 전원은 드라이버와 모터 사양에 맞추고, 드라이버와 ESP32-S3의 GND를 공유한다. 마이크 핀은 `audio_capture.c`에서 지정하며, 모터와 버튼 핀은 `idf.py menuconfig`의 **Directional Haptic** 메뉴에서 설정한다. [마이크 핀 정의](../components/audio_capture/audio_capture.c) · [햅틱 설정](../main/Kconfig.projbuild)

## 2. Audio/DSP

| 항목 | 설정값 |
|---|---|
| 샘플링 주파수 | 48,000 Hz |
| 프레임 길이 | 채널당 1,024 샘플, 약 21.33 ms |
| I2S | Philips 스테레오, 채널당 32비트 슬롯, signed 24비트 PCM |
| 마이크 간격 | `real_002` 실측 약 8 cm |
| GCC-PHAT | FFT 2,048, 최대 lag ±14 샘플 |
| VAD RMS 임계값 | 0.003 |
| DOA 최소 peak | 0.15 |

한 채널이라도 RMS가 0.003 이상이면 GCC-PHAT으로 도착 시간 차이를 추정한다. 피크 주변 세 값을 보간해 소수 샘플 단위의 lag를 구하고, 유효한 lag가 0.30보다 크면 `DIR_LEFT`, -0.30보다 작으면 `DIR_RIGHT`, 그 사이면 중앙 후보로 분류한다. 중앙 후보에서 한 채널의 RMS가 반대쪽의 1.4배 이상이면 큰 쪽으로 판정하고, 그 외에는 `DIR_CENTER`를 유지한다. VAD 기준 미달, 유효하지 않은 추정, 최소 peak 미달은 `DIR_UNKNOWN`으로 기록한다. 디버그 로그의 `RMS fallback: 1`은 RMS로 방향을 보정한 경우다.

[audio_dsp.h](../components/audio_dsp/include/audio_dsp.h)의 `audio_dsp_init()`을 시작 시 한 번 호출한다. 이후 한 태스크에서 `audio_dsp_read(&result)`를 반복 호출해 한 프레임씩 처리한다. 성공한 호출은 무음 프레임도 큐로 전달하며, 수신 오류는 로그에 남긴다.

## 3. 방향 결과와 진동

[audio DSP 태스크](../main/app_main.c)는 [direction_result_t](../components/common/include/direction_types.h)를 FreeRTOS 방향 큐에 넣고, 방향 태스크가 꺼내 [방향 필터](../components/direction_filter/direction_filter.c)에 전달한다.

| 필드 | 의미 |
|---|---|
| `timestamp_ms` | 부팅 후 방향 결과가 생성된 시각(ms) |
| `direction` | `DIR_LEFT`, `DIR_CENTER`, `DIR_RIGHT`, `DIR_UNKNOWN` |
| `confidence` | 0~1 범위의 GCC-PHAT peak 기반 지표. RMS로 방향을 보정해도 이 값은 유지된다. |

필터는 기본 500 ms 구간에서 신뢰도 0.30 이상인 좌·중앙·우 판정을 집계한다. `real_002` 보드에서는 최소 신뢰도를 0.20으로 설정했다. 유효 표가 두 개 이상이고 한 방향이 과반을 차지하면 그 방향을 확정한다. 첫 방향이 확정되거나 확정 방향이 바뀔 때 진동을 요청한다. 유효한 입력이 3초 넘게 없으면 확정 방향을 초기화한다. [방향 필터 설정](../main/Kconfig.projbuild) · [real_002 실험 조건](../data/raw/real_002.csv)

| 확정 방향 | 진동 이벤트 | 모터 |
|---|---|---|
| 왼쪽 | `VIB_LEFT` | 왼쪽 |
| 중앙 | `VIB_BOTH` | 양쪽 |
| 오른쪽 | `VIB_RIGHT` | 오른쪽 |

[햅틱 태스크](../components/haptic/haptic.c)는 LEDC PWM 5 kHz로 모터를 구동한다. 펄스 길이는 기본 200 ms, 다음 펄스까지 쉬는 시간은 100 ms, 듀티는 100%다. 진동 요청이 대기 중이면 새 요청이 이전 대기 요청을 덮어쓴다. 펄스 길이, 간격, 듀티는 **Directional Haptic** 메뉴에서 조정한다.

## 4. 보드에서 확인할 동작

- **모의 입력 모드**에서는 `Use mock direction source`를 켜고 빌드한다. 모니터에 표시되는 방향과 왼쪽·양쪽·오른쪽 모터 동작이 일치하는지 확인한다.
- **실제 마이크 모드**에서는 모의 입력을 끄고 빌드한다. 왼쪽, 정면, 오른쪽에서 차례로 소리를 내고 원시 방향, 확정 방향, 모터 출력을 비교한다.
- 실제 마이크 모드에서 라벨 버튼을 누를 때마다 `LEFT` → `CENTER` → `RIGHT` → `UNKNOWN`(무음) 순으로 기준 방향이 기록된다. 각 구간의 시작과 함께 한 번씩 누르고 `T` 로그를 확인한다.

| 로그 | CSV 형식 |
|---|---|
| 방향 | `D,시각_ms,원시방향,신뢰도,확정방향,진동이벤트` |
| 햅틱 | `H,시각_ms,진동이벤트,지연_us` |
| 실험 라벨 | `T,시각_ms,기준방향` |

햅틱 로그의 지연은 방향 태스크가 큐에서 결과를 꺼낸 시점부터 햅틱 태스크가 PWM 출력을 갱신한 직후까지다. 실제 진동이 시작되는 시각과 마이크 입력부터의 전체 지연은 보드 실험에서 따로 측정한다.

## 5. 실험 로그 저장과 분석

### 보드 로그 수집

펌웨어를 올린 뒤 열려 있는 시리얼 모니터를 닫는다. ESP-IDF 환경을 활성화한 터미널에서 새 실행 이름과 보드 포트를 지정한다. 포트를 생략하면 `ESPPORT` 또는 `/dev/ttyUSB0`을 사용한다. `idf.py`가 없는 경우에도 활성 Python 환경에 `esp_idf_monitor`가 설치되어 있으면 수집 스크립트가 모니터를 직접 실행한다.

```sh
bash experiments/run.sh record real_003 /dev/ttyACM0 \
    --mic-spacing-cm 8 --notes "RMS 1.4배, 최소 신뢰도 20%"
```

모니터에 `D` 로그가 보이면 기록 중이다. 정답 라벨을 남기며 실험하고, 끝나면 `Ctrl+]`로 닫는다. 원본은 `data/raw/real_003.log`, 실험 조건은 `data/raw/real_003.csv`에 저장된다. 모의 입력을 쓰는 경우 `--mode mock`을 붙인다. 화자 거리도 측정했다면 `--speaker-distance-cm`으로 기록한다. 원본 `.log`는 로컬에 저장되므로 재분석에 쓸 파일은 보관한다.

### 로그 분석

보드 기본값인 최소 신뢰도 30%로 수집한 로그는 `bash experiments/run.sh analyze 실행이름`으로 분석한다. `real_002`와 같은 20% 설정으로 측정한 라벨 포함 로그는 `--min-conf 0.20`을 지정한다.

```sh
python3 experiments/analyze_latency.py data/raw/real_003.log \
    --min-conf 0.20 --windows 0 200 500 800 \
    --csv data/processed/real_003_summary.csv \
    --haptic-csv data/processed/real_003_haptic.csv
```

요약 CSV는 `D`의 원시 방향을 다시 필터링하고 `T`의 기준 시각과 비교해 안정화 시간별 감지율, 오진동 수, 평균 확정 지연을 계산한다. 햅틱 CSV는 보드가 기록한 `H` 이벤트와 PWM 출력까지의 지연을 담는다. `real_002`에는 `T`가 0건이므로, 원본을 보유한 환경에서 햅틱 CSV만 아래처럼 내보낼 수 있다.

```sh
python3 experiments/analyze_latency.py data/raw/real_002.log \
    --haptic-csv data/processed/real_002_haptic.csv
```

보드 없이 요약 분석을 확인하려면 저장소에 포함된 가상 로그를 사용한다. [샘플 로그](../sample.log)

```sh
python3 experiments/analyze_latency.py sample.log --csv data/processed/sample_summary.csv
```
