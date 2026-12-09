#pragma once
/* 진동모터 2개 제어 (LEDC PWM).
 * 회로: GPIO -> 저항(1k) -> NPN 트랜지스터(또는 로직레벨 MOSFET) 베이스/게이트,
 *       모터는 전원(+)과 트랜지스터 사이, 모터 양단에 역방향 보호(플라이백) 다이오드.
 *       GPIO에 모터를 직접 연결하지 말 것. */
#include "direction_types.h"

void haptic_init(void);
/* 진동 이벤트 요청. 논블로킹. 진동 중에 들어온 요청은 최신 1개만 유지(중복 진동 방지). */
void haptic_post(vib_event_t ev, int64_t t_cmd_us);
void haptic_task(void *arg);
