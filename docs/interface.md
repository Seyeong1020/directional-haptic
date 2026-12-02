# Audio/DSP Interface

## 1. 개발환경

- Target: ESP32-S3
- ESP-IDF: v6.0.2
- Language: C
- Microphone: INMP441 × 2

## 2. 오디오 설정

| 항목 | 설정값 |
|---|---|
| Sampling Rate | 48000 Hz |
| Frame Size | 1024 samples/channel |
| Frame Duration | 약 21.33 ms |
| I2S Mode | Stereo / Philips |
| Slot Width | 32 bit |
| PCM Data | Signed 24 bit |

## 3. GPIO 설정

| 기능 | GPIO |
|---|---|
| I2S BCLK | 4 |
| I2S WS | 5 |
| I2S SD | 6 |

GPIO는 통합 전 핀 충돌 여부 및 실제 보드 핀맵 확인 필요.

## 4. 공통 데이터 인터페이스

파일: `components/common/include/direction_types.h`

- `direction_t`: UNKNOWN, LEFT, CENTER, RIGHT
- `direction_result_t`
  - `timestamp_ms`: 방향 결과 생성 시각
  - `direction`: 원시 방향 추정 결과
  - `confidence`: GCC-PHAT peak 기반 지표 (0~1, 정답 확률은 아님)

## 5. 방향 분류 기준

- Lag > 3: LEFT
- Lag < -3: RIGHT
- -3 ≤ Lag ≤ 3: CENTER
- 무음 또는 유효하지 않은 추정: UNKNOWN

## 6. 초기 알고리즘 설정

- Microphone Distance: 10 cm
- GCC FFT Size: 2048
- Maximum Lag: ±14 samples
- VAD RMS Threshold: 0.003
- DOA Minimum Peak: 0.15

임계값은 실제 하드웨어 실험 후 보정 예정.

## 7. 통합 방식

Audio/DSP 모듈에서 생성한 `direction_result_t`를 FreeRTOS Queue를 통해 System/Haptic 모듈로 전달한다.

매 오디오 프레임마다 원시 방향 결과를 생성하며 무음 상태에서도 UNKNOWN을 전달한다. 실제 전달 주기는 보드에서 측정해야 한다.

방향 안정화, 방향 전환 감지 및 진동 제어는 System/Haptic 모듈에서 처리한다.