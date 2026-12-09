#pragma once
/* A -> B 방향 결과 전달용 FreeRTOS Queue 래퍼.
 * A는 방향을 추정할 때마다 direction_bus_publish()만 호출하면 된다. */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "direction_types.h"

bool     direction_bus_init(size_t length);
/* 논블로킹. 큐가 가득 차면 가장 오래된 항목을 버리고 넣는다(최신 데이터 우선). */
bool     direction_bus_publish(const direction_result_t *r);
bool     direction_bus_receive(direction_result_t *r, TickType_t timeout);
uint32_t direction_bus_dropped(void);
/* 공용 시간 기준 [ms] */
uint32_t direction_now_ms(void);
