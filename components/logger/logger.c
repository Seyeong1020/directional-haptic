#include "logger.h"
#include <inttypes.h>
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

typedef struct {
    char        type;
    uint32_t    ts_ms;
    direction_t raw, stable;
    float       conf;
    vib_event_t ev;
    int32_t     latency_us;
} rec_t;

static QueueHandle_t s_q;
static volatile uint32_t s_dropped;

static void put(const rec_t *r)
{
    if (s_q && xQueueSend(s_q, r, 0) != pdTRUE) s_dropped++;
}

static void logger_task(void *arg)
{
    rec_t r;
    for (;;) {
        if (xQueueReceive(s_q, &r, portMAX_DELAY) != pdTRUE) continue;
        switch (r.type) {
        case 'D':
            printf("D,%" PRIu32 ",%s,%.2f,%s,%s\n", r.ts_ms, direction_name(r.raw),
                   (double)r.conf, direction_name(r.stable), vib_event_name(r.ev));
            break;
        case 'H':
            printf("H,%" PRIu32 ",%s,%" PRId32 "\n", r.ts_ms, vib_event_name(r.ev), r.latency_us);
            break;
        case 'T':
            printf("T,%" PRIu32 ",%s\n", r.ts_ms, direction_name(r.raw));
            break;
        }
    }
}

void logger_init(void)
{
    s_q = xQueueCreate(64, sizeof(rec_t));
    xTaskCreate(logger_task, "logger", 3072, NULL, 2, NULL);
}

void logger_log_direction(uint32_t ts_ms, direction_t raw, float conf,
                          direction_t stable, vib_event_t ev)
{
    rec_t r = {.type = 'D', .ts_ms = ts_ms, .raw = raw, .conf = conf, .stable = stable, .ev = ev};
    put(&r);
}

void logger_log_haptic(uint32_t ts_ms, vib_event_t ev, int32_t latency_us)
{
    rec_t r = {.type = 'H', .ts_ms = ts_ms, .ev = ev, .latency_us = latency_us};
    put(&r);
}

void logger_log_truth(uint32_t ts_ms, direction_t truth)
{
    rec_t r = {.type = 'T', .ts_ms = ts_ms, .raw = truth};
    put(&r);
}

uint32_t logger_dropped(void) { return s_dropped; }
