#pragma once
/* UART(printf)로 CSV 로그 출력. 논블로킹 큐 -> 낮은 우선순위 Task가 출력.
 *   D,timestamp_ms,raw,confidence,stable,event      방향 처리 결과
 *   H,timestamp_ms,event,latency_us                 진동 시작 (내부 지연: 방향 입력 처리 -> 모터 ON)
 *   T,timestamp_ms,direction                        정답(truth) 변화 시점
 * 그 외 ESP_LOG 줄은 분석 스크립트가 무시한다. */
#include <stdint.h>
#include "direction_types.h"

void logger_init(void);
void logger_log_direction(uint32_t ts_ms, direction_t raw, float conf,
                          direction_t stable, vib_event_t ev);
void logger_log_haptic(uint32_t ts_ms, vib_event_t ev, int32_t latency_us);
void logger_log_truth(uint32_t ts_ms, direction_t truth);
uint32_t logger_dropped(void);
