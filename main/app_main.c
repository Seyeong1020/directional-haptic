/* B 담당: FreeRTOS 통합
 *
 *   [A: dsp / mock] --direction_bus(Queue)--> direction_task --haptic_post--> haptic_task
 *                                                   |                              |
 *                                                   +-----------logger_task <------+
 *
 * 우선순위: (A의 audio/dsp 6~7) > direction 5 = haptic 5 > button 3 > logger 2
 */
#include <stdio.h>
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "sdkconfig.h"

#include "audio_dsp.h"
#include "direction_bus.h"
#include "direction_filter.h"
#include "haptic.h"
#include "logger.h"
#include "mock_direction.h"

static const char *TAG = "app";

static void direction_task(void *arg)
{
    df_config_t cfg = {
        .window_ms        = CONFIG_DH_STABILIZE_MS,
        .min_votes        = CONFIG_DH_MIN_VOTES,
        .min_confidence   = CONFIG_DH_MIN_CONFIDENCE_PCT / 100.0f,
        .silence_reset_ms = CONFIG_DH_SILENCE_RESET_MS,
    };
    df_t filter;
    df_init(&filter, &cfg);

    for (;;) {
        direction_result_t r;
        if (direction_bus_receive(&r, pdMS_TO_TICKS(100))) {
            int64_t t_in = esp_timer_get_time();
            df_output_t o;
            df_update(&filter, &r, &o);
            logger_log_direction(r.timestamp_ms, o.raw, r.confidence, o.stable, o.event);
            if (o.event != VIB_NONE) haptic_post(o.event, t_in);
        } else {
            df_tick(&filter, direction_now_ms());   /* 입력이 없어도 침묵 타임아웃 처리 */
        }
    }
}

#if !CONFIG_DH_USE_MOCK_SOURCE
static void audio_dsp_task(void *arg)
{
    for (;;) {
        direction_result_t result;
        esp_err_t err = audio_dsp_read(&result);
        if (err == ESP_OK) {
            direction_bus_publish(&result);
        } else {
            ESP_LOGW(TAG, "Audio read failed: %s", esp_err_to_name(err));
            vTaskDelay(1);
        }
    }
}

/* 실제 마이크 실험용: 버튼을 누를 때마다 정답 라벨을 LEFT->CENTER->RIGHT->UNKNOWN(침묵) 순으로 기록.
 * 화자가 위치를 바꾸는 순간에 누르면 T 로그가 정답 변화 시각이 된다. (사람 반응 오차가 있음) */
static void mark_button_task(void *arg)
{
    const gpio_num_t pin = CONFIG_DH_MARK_BUTTON_GPIO;
    gpio_config_t io = {
        .pin_bit_mask = 1ULL << pin,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&io);

    static const direction_t CYCLE[] = {DIR_LEFT, DIR_CENTER, DIR_RIGHT, DIR_UNKNOWN};
    int idx = 0, prev = 1;
    for (;;) {
        int level = gpio_get_level(pin);
        if (prev == 1 && level == 0) {                      /* 눌림(falling edge) */
            logger_log_truth(direction_now_ms(), CYCLE[idx]);
            ESP_LOGI(TAG, "truth = %s", direction_name(CYCLE[idx]));
            idx = (idx + 1) % 4;
            vTaskDelay(pdMS_TO_TICKS(200));                 /* 디바운스 */
        }
        prev = level;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}
#endif

void app_main(void)
{
    logger_init();
    ESP_ERROR_CHECK(direction_bus_init(16) ? ESP_OK : ESP_ERR_NO_MEM);
#if !CONFIG_DH_USE_MOCK_SOURCE
    ESP_ERROR_CHECK(audio_dsp_init());
#endif
    haptic_init();

    xTaskCreate(haptic_task,    "haptic",    3072, NULL, 5, NULL);
    xTaskCreate(direction_task, "direction", 4096, NULL, 5, NULL);

#if CONFIG_DH_USE_MOCK_SOURCE
    xTaskCreate(mock_direction_task, "mock_dir", 3072, NULL, 4, NULL);
    ESP_LOGI(TAG, "mock source, window=%d ms", CONFIG_DH_STABILIZE_MS);
#else
    ESP_ERROR_CHECK(xTaskCreate(audio_dsp_task, "audio_dsp", 4096, NULL, 6, NULL) == pdPASS
                        ? ESP_OK : ESP_ERR_NO_MEM);
    xTaskCreate(mark_button_task, "mark_btn", 2560, NULL, 3, NULL);
    ESP_LOGI(TAG, "real source, window=%d ms", CONFIG_DH_STABILIZE_MS);
#endif
}
