#include "haptic.h"
#include "driver/ledc.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "logger.h"
#include "sdkconfig.h"

#ifndef CONFIG_DH_MOTOR_LEFT_GPIO
#define CONFIG_DH_MOTOR_LEFT_GPIO 4
#endif
#ifndef CONFIG_DH_MOTOR_RIGHT_GPIO
#define CONFIG_DH_MOTOR_RIGHT_GPIO 5
#endif
#ifndef CONFIG_DH_PULSE_MS
#define CONFIG_DH_PULSE_MS 200
#endif
#ifndef CONFIG_DH_COOLDOWN_MS
#define CONFIG_DH_COOLDOWN_MS 100
#endif
#ifndef CONFIG_DH_DUTY_PERCENT
#define CONFIG_DH_DUTY_PERCENT 100
#endif

#define PWM_FREQ_HZ  5000
#define PWM_MAX_DUTY 255            /* 8-bit */

typedef struct { vib_event_t ev; int64_t t_cmd_us; } cmd_t;

static QueueHandle_t s_q;
static const int s_pins[2] = {CONFIG_DH_MOTOR_LEFT_GPIO, CONFIG_DH_MOTOR_RIGHT_GPIO};

static void motor_set(int ch, uint32_t duty)
{
    ledc_set_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)ch, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, (ledc_channel_t)ch);
}

void haptic_init(void)
{
    ledc_timer_config_t t = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_8_BIT,
        .timer_num = LEDC_TIMER_0,
        .freq_hz = PWM_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&t));

    for (int i = 0; i < 2; i++) {
        ledc_channel_config_t c = {
            .gpio_num = s_pins[i],
            .speed_mode = LEDC_LOW_SPEED_MODE,
            .channel = (ledc_channel_t)i,
            .intr_type = LEDC_INTR_DISABLE,
            .timer_sel = LEDC_TIMER_0,
            .duty = 0,
            .hpoint = 0,
        };
        ESP_ERROR_CHECK(ledc_channel_config(&c));
    }
    s_q = xQueueCreate(1, sizeof(cmd_t));   /* 길이 1 + Overwrite = 최신 요청만 유지 */
}

void haptic_post(vib_event_t ev, int64_t t_cmd_us)
{
    cmd_t c = {.ev = ev, .t_cmd_us = t_cmd_us};
    if (s_q) xQueueOverwrite(s_q, &c);
}

void haptic_task(void *arg)
{
    const uint32_t duty = PWM_MAX_DUTY * CONFIG_DH_DUTY_PERCENT / 100;
    cmd_t c;
    for (;;) {
        if (xQueueReceive(s_q, &c, portMAX_DELAY) != pdTRUE || c.ev == VIB_NONE) continue;

        bool left  = (c.ev == VIB_LEFT  || c.ev == VIB_BOTH);
        bool right = (c.ev == VIB_RIGHT || c.ev == VIB_BOTH);

        motor_set(0, left ? duty : 0);
        motor_set(1, right ? duty : 0);
        int64_t t_on = esp_timer_get_time();
        logger_log_haptic((uint32_t)(t_on / 1000), c.ev, (int32_t)(t_on - c.t_cmd_us));

        vTaskDelay(pdMS_TO_TICKS(CONFIG_DH_PULSE_MS));
        motor_set(0, 0);
        motor_set(1, 0);
        vTaskDelay(pdMS_TO_TICKS(CONFIG_DH_COOLDOWN_MS));   /* 연속 진동 사이 최소 간격 */
    }
}
