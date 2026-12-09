#include "mock_direction.h"
#include "direction_bus.h"
#include "esp_random.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "logger.h"

typedef struct
{
    direction_t truth;
    uint32_t dur_ms;
    uint8_t err_pct;
} phase_t;

/* 정답 시나리오. err_pct: 잘못된 방향이 섞여 들어올 확률 */
static const phase_t SCRIPT[] = {
    {DIR_LEFT, 3000, 0},
    {DIR_RIGHT, 3000, 0},
};
#define PERIOD_MS 100 /* A의 방향 출력 주기 가정 */

static direction_result_t make_result(const phase_t *p)
{
    direction_result_t r = {.timestamp_ms = direction_now_ms()};
    if (p->truth == DIR_UNKNOWN)
    {
        r.direction = DIR_UNKNOWN;
        r.confidence = 0.1f;
        return r;
    }
    r.direction = p->truth;
    r.confidence = 0.5f + (esp_random() % 40) / 100.0f;
    if ((esp_random() % 100) < p->err_pct)
    { /* 오판 주입 */
        direction_t wrong;
        do
        {
            wrong = (direction_t)(1 + esp_random() % 3);
        } while (wrong == p->truth);
        r.direction = wrong;
    }
    else if ((esp_random() % 100) < 5)
    { /* 가끔 UNKNOWN */
        r.direction = DIR_UNKNOWN;
        r.confidence = 0.2f;
    }
    return r;
}

void mock_direction_task(void *arg)
{
    for (;;)
    {
        for (size_t i = 0; i < sizeof(SCRIPT) / sizeof(SCRIPT[0]); i++)
        {
            const phase_t *p = &SCRIPT[i];
            uint32_t start = direction_now_ms();
            logger_log_truth(start, p->truth);
            while ((uint32_t)(direction_now_ms() - start) < p->dur_ms)
            {
                direction_result_t r = make_result(p);
                direction_bus_publish(&r);
                vTaskDelay(pdMS_TO_TICKS(PERIOD_MS));
            }
        }
    }
}
