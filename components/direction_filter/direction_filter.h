#pragma once
/* 방향 안정화(Majority Vote) + 방향 전환 감지(State Machine)
 * ESP-IDF에 의존하지 않으므로 PC(gcc)에서 단위 테스트 가능. */
#include <stdbool.h>
#include <stdint.h>
#include "direction_types.h"

#define DF_MAX_SAMPLES 64

typedef struct {
    uint32_t window_ms;        /* 안정화 시간. 0 = 필터 미적용(비교 기준) */
    uint8_t  min_votes;        /* 방향 확정에 필요한 최소 유효 표 수 (window 0이면 1로 강제) */
    float    min_confidence;   /* 이 값 미만이면 UNKNOWN 취급 */
    uint32_t silence_reset_ms; /* 유효 방향이 이 시간 이상 없으면 이전 방향 초기화 */
} df_config_t;

typedef struct { uint32_t ts; direction_t dir; } df_sample_t;

typedef struct {
    df_config_t  cfg;
    df_sample_t  buf[DF_MAX_SAMPLES];
    uint8_t      head, count;
    direction_t  confirmed;     /* 확정된 이전 유효 방향 (UNKNOWN = 없음) */
    bool         has_valid;
    uint32_t     last_valid_ts;
} df_t;

typedef struct {
    direction_t raw;
    direction_t stable;         /* 확정 방향 (UNKNOWN/침묵 중에는 이전 값 유지) */
    vib_event_t event;          /* 이번 입력에서 발생한 진동 이벤트 */
} df_output_t;

void df_init(df_t *f, const df_config_t *cfg);
/* 방향 결과 1개 입력 */
void df_update(df_t *f, const direction_result_t *r, df_output_t *out);
/* 입력이 오지 않는 동안에도 침묵 타임아웃을 처리하기 위해 주기 호출 */
void df_tick(df_t *f, uint32_t now_ms);
/* 새로 확정된 방향 -> 진동 이벤트 */
vib_event_t df_event_for(direction_t dir);
