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

INMP441 → I2S/DMA → VAD → GCC-PHAT/TDOA → DOA → Direction Filter → Haptic Feedback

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

## Build

ESP-IDF 환경 활성화 후 실행:

`idf.py set-target esp32s3`

`idf.py build`

## Development Status

- [x] Audio Capture 기본 구현
- [x] VAD 구현
- [x] GCC-PHAT 구현
- [x] DOA 방향 분류 구현
- [x] Audio/DSP 가상 데이터 통합 테스트
- [ ] 실제 마이크 입력 검증
- [x] System/Haptic 모듈 통합
- [ ] 성능 평가 및 최적화

## Interface

Audio/DSP 모듈은 `direction_result_t`를 통해 원시 방향 추정 결과를 전달한다.

자세한 인터페이스는 `docs/interface.md`를 참고한다.

마이크 기본 핀은 BCLK 4, WS 5, SD 6이며 모터 기본 핀은 왼쪽 7, 오른쪽 8이다. 실제 배선에 맞춰 `idf.py menuconfig`의 Directional Haptic 메뉴에서 모터 핀을 설정한다. 모의 방향 입력도 같은 메뉴에서 선택할 수 있다.
