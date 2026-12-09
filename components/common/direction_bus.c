#include "direction_bus.h"
#include "freertos/queue.h"
#include "esp_timer.h"

static QueueHandle_t s_q;
static volatile uint32_t s_dropped;

bool direction_bus_init(size_t length)
{
    s_q = xQueueCreate(length, sizeof(direction_result_t));
    return s_q != NULL;
}

bool direction_bus_publish(const direction_result_t *r)
{
    if (!s_q) return false;
    if (xQueueSend(s_q, r, 0) == pdTRUE) return true;

    direction_result_t old;                 /* 가득 참: 오래된 것 하나 버림 */
    xQueueReceive(s_q, &old, 0);
    s_dropped++;
    return xQueueSend(s_q, r, 0) == pdTRUE;
}

bool direction_bus_receive(direction_result_t *r, TickType_t timeout)
{
    return s_q && xQueueReceive(s_q, r, timeout) == pdTRUE;
}

uint32_t direction_bus_dropped(void) { return s_dropped; }

uint32_t direction_now_ms(void) { return (uint32_t)(esp_timer_get_time() / 1000); }
