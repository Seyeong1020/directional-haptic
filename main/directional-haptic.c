#include "esp_log.h"
#include "esp_timer.h"

#include "audio_capture.h"
#include "vad.h"
#include "gcc_phat.h"
#include "doa.h"

static int32_t left[AUDIO_FRAME_SIZE];
static int32_t right[AUDIO_FRAME_SIZE];

_Static_assert(
    AUDIO_SAMPLE_RATE == GCC_SAMPLE_RATE,
    "Sample rate mismatch"
);

_Static_assert(
    AUDIO_FRAME_SIZE == GCC_FRAME_SIZE,
    "Frame size mismatch"
);

void app_main(void)
{
    ESP_LOGI("MAIN", "Starting Audio/DSP system");

    ESP_ERROR_CHECK(audio_capture_init());

    unsigned int frame_count = 0;

    while (1) {
        // 1. Audio Capture
        esp_err_t ret = audio_capture_read(
            left,
            right,
            AUDIO_FRAME_SIZE
        );

        if (ret != ESP_OK) {
            ESP_LOGE(
                "AUDIO",
                "Read failed: %s",
                esp_err_to_name(ret)
            );

            continue;
        }

        frame_count++;

        // 2. Voice Activity Detection
        vad_result_t vad = vad_analyze(
            left,
            right,
            AUDIO_FRAME_SIZE
        );

        // 3. GCC-PHAT / TDOA
        gcc_phat_result_t gcc_result = {0};

        if (vad.active) {
            gcc_result = gcc_phat_estimate(
                left,
                right,
                AUDIO_FRAME_SIZE
            );
        }

        // 4. Timestamp
        uint32_t timestamp_ms =
            (uint32_t)(esp_timer_get_time() / 1000);

        // 5. Direction Classification
        direction_result_t direction =
            doa_classify(
                &gcc_result,
                timestamp_ms
            );

        // 6. Debug Logging
        if (frame_count % 10 == 0) {
            ESP_LOGI(
                "DOA",
                "VAD: %s, Lag: %d, "
                "TDOA: %.2f us, "
                "Direction: %s, Confidence: %.3f",
                vad.active ? "YES" : "NO",
                gcc_result.lag,
                gcc_result.tdoa * 1000000.0f,
                doa_direction_to_string(
                    direction.direction
                ),
                direction.confidence
            );
        }

        // TODO:
        // Send direction result to B's FreeRTOS Queue
        // xQueueSend(direction_queue, &direction, 0); -> 이런 식으로 방향 결과 전달
        
    }
}