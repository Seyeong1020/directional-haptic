# Directional Haptic

ESP32-S3 기반 2채널 발화 방향 감지 및 촉각 피드백 시스템

## Project Overview

다인 대화 환경에서 두 개의 마이크를 이용해 발화 방향을 추정하고, 방향이 변경되었을 때 진동을 통해 사용자에게 전달하는 시스템이다.

## Hardware

- ESP32-S3
- INMP441 I2S Microphone × 2
- 진동 모터 2개와 모터 드라이버

## Development Environment

- ESP-IDF v6.0.2
- C / Python
- FreeRTOS

## System Architecture

INMP441 → I2S/DMA → VAD → GCC-PHAT/TDOA → DOA → FreeRTOS 방향 큐 → 방향 필터 → 진동 모터

## Team Roles

### 오세영 — Audio / DSP

- I2S 및 DMA 오디오 수집
- VAD
- GCC-PHAT 및 TDOA
- 발화 방향 분류
- 방향 추정 정확도 분석

### 조민서 — System / Haptic

- FreeRTOS Task 및 Queue
- 방향 안정화
- 방향 전환 감지
- 진동모터 제어
- 반응 지연시간 및 오진동 분석

## 배선

| 기능 | ESP32-S3 GPIO |
|---|---:|
| 마이크 SCK / BCLK | 7 |
| 마이크 WS | 8 |
| 마이크 SD | 6 |
| 왼쪽 모터 드라이버 PWM | 4 |
| 오른쪽 모터 드라이버 PWM | 5 |
| 실험 라벨 버튼 | 0 |

두 INMP441은 3V3와 GND에 연결하고 SCK, WS, SD를 공유한다. 왼쪽 마이크의 L/R은 GND에, 오른쪽 마이크의 L/R은 3V3에 연결한다. 모터는 드라이버에 연결하고 드라이버와 ESP32-S3의 GND를 공유한다. [상세 배선표](docs/interface.md#1-배선)

## 빌드 및 실행

ESP-IDF 환경을 활성화한 뒤 보드를 연결한다. 아래의 `/dev/ttyACM0`은 실제 시리얼 포트에 맞춰 바꾼다.

```sh
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

기본 입력은 실제 마이크다. 마이크 없이 진동 모터를 확인하려면 `idf.py menuconfig`의 **Directional Haptic** 메뉴에서 **Use mock direction source**를 켜고 다시 빌드한다. 같은 메뉴에서 모터 핀과 진동 설정을 바꿀 수 있다.

## 보드 실험 `real_002`

실제 ESP32-S3 보드에서 마이크 간격 약 8 cm, RMS 보정 1.4배, 최소 신뢰도 20%로 수집한 로그다. 약 52초 동안 방향 프레임 2,391개와 PWM 출력 11회가 기록됐다. PWM 출력은 왼쪽 2회, 오른쪽 3회, 양쪽 6회였다. 방향별 감지율을 평가하려면 `T` 라벨을 붙여 추가로 측정해야 한다. 이번 로그의 `T` 기록은 0건이었다. [실험 조건 CSV](data/raw/real_002.csv)

원본은 수집 환경의 `data/raw/real_002.log`에 있다. 이 파일은 Git의 `*.log` 제외 규칙이 적용된다. 새로 클론한 환경에서는 저장소의 가상 로그로 분석을 실행해볼 수 있다. [샘플 로그](sample.log)

같은 조건으로 다시 측정하려면 **Directional Haptic** → **Minimum confidence [%]**를 기본값 30에서 20으로 바꿔 빌드하고 플래시한다. 열려 있는 모니터를 닫고 새 실행 이름으로 기록을 시작한다. [로그 수집 및 분석 방법](docs/interface.md#5-실험-로그-저장과-분석)
