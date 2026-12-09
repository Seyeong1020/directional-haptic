#pragma once
/* A(Audio/DSP)와 B(System/Haptic)가 공유하는 자료형. 변경 시 두 사람이 합의할 것. */
#include <stdint.h>

typedef enum {
    DIR_UNKNOWN = 0,
    DIR_LEFT,
    DIR_CENTER,
    DIR_RIGHT
} direction_t;

/* A -> B 로 전달되는 방향 추정 결과
 * timestamp_ms : 측정 시각 [ms]. direction_now_ms() 기준(부팅 후 경과 시간)
 * confidence   : 0.0 ~ 1.0 (A가 GCC-PHAT 피크 대비 값 등으로 정의, 클수록 신뢰) */
typedef struct {
    uint32_t    timestamp_ms;
    direction_t direction;
    float       confidence;
} direction_result_t;

/* 진동 이벤트 */
typedef enum {
    VIB_NONE = 0,
    VIB_LEFT,
    VIB_RIGHT,
    VIB_BOTH
} vib_event_t;

static inline const char *direction_name(direction_t d)
{
    switch (d) {
    case DIR_LEFT:   return "LEFT";
    case DIR_CENTER: return "CENTER";
    case DIR_RIGHT:  return "RIGHT";
    default:         return "UNKNOWN";
    }
}

static inline const char *vib_event_name(vib_event_t e)
{
    switch (e) {
    case VIB_LEFT:  return "VIB_LEFT";
    case VIB_RIGHT: return "VIB_RIGHT";
    case VIB_BOTH:  return "VIB_BOTH";
    default:        return "NONE";
    }
}
