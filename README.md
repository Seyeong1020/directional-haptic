# Directional Haptic

ESP32-S3 기반 2채널 발화 방향 감지 및 촉각 피드백 시스템

## Project Overview

다인 대화 환경에서 두 개의 마이크를 이용해 발화 방향을 추정하고, 방향이 변경되었을 때 진동을 통해 사용자에게 전달하는 시스템이다.

## Hardware

- ESP32-S3
- INMP441 I2S Microphone × 2
- Vibration Motor × 2

## Development Environment

- ESP-IDF v6.0.2
- C / Python
- FreeRTOS

## System Architecture

INMP441 → I2S/DMA → VAD → GCC-PHAT/TDOA → DOA → FreeRTOS 방향 큐 → 방향 필터 → 진동 모터

## Team Roles

### A — Audio / DSP

- I2S 및 DMA 오디오 수집
- VAD
- GCC-PHAT 및 TDOA
- 발화 방향 분류
- 방향 추정 정확도 분석

### B — System / Haptic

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

두 INMP441은 SCK, WS, SD를 공유한다. 왼쪽 마이크의 L/R은 GND에, 오른쪽 마이크의 L/R은 3V3에 연결한다. [전체 배선과 인터페이스](docs/interface.md)를 참고한다.

## 빌드 및 실행

ESP-IDF 환경을 활성화한 뒤 보드를 연결한다. 아래의 `/dev/ttyUSB0`은 보드가 연결된 시리얼 포트로 바꾼다.

```sh
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

기본 입력은 실제 마이크다. 마이크 없이 진동 모터를 확인하려면 `idf.py menuconfig`의 **Directional Haptic** 메뉴에서 **Use mock direction source**를 켜고 다시 빌드한다. 같은 메뉴에서 모터 핀과 진동 설정을 바꿀 수 있다.

## Development Status

- [x] Audio Capture 기본 구현
- [x] VAD 구현
- [x] GCC-PHAT 구현
- [x] DOA 방향 분류 구현
- [x] Audio/DSP 가상 데이터 통합 테스트
- [ ] 실제 마이크 입력 검증
- [x] System/Haptic 모듈 통합
- [ ] 성능 평가 및 최적화
