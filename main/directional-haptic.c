#include "esp_log.h"
#include "audio_dsp.h"

void app_main(void)
{
    ESP_ERROR_CHECK(audio_dsp_init());

    unsigned int frame_count = 0;

    while (1) {
        direction_result_t result;

        esp_err_t ret = audio_dsp_read(&result);

        if (ret != ESP_OK) {
            ESP_LOGE(
                "AUDIO_DSP",
                "Read failed: %s",
                esp_err_to_name(ret)
            );
            continue;
        }

        if (++frame_count % 10 == 0) {
            ESP_LOGI(
                "AUDIO_DSP",
                "Direction: %d, Confidence: %.3f",
                (int)result.direction,
                result.confidence
            );
        }
    }
}

        // TODO:
        // Send direction result to B's FreeRTOS Queue
        // xQueueSend(direction_queue, &direction, 0); -> 이런 식으로 방향 결과 전달
