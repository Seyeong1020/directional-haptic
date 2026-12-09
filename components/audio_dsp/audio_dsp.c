#include "audio_dsp.h"

#include "audio_capture.h"
#include "vad.h"
#include "gcc_phat.h"
#include "doa.h"
#include "esp_timer.h"
#include "esp_log.h"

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

esp_err_t audio_dsp_init(void)
{
    return audio_capture_init();
}

esp_err_t audio_dsp_read(direction_result_t *result)
{
    if (result == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    // 1. Audio Capture
    esp_err_t ret = audio_capture_read(
        left,
        right,
        AUDIO_FRAME_SIZE
    );

    if (ret != ESP_OK) {
        return ret;
    }

    // 2. VAD
    vad_result_t vad = vad_analyze(
        left,
        right,
        AUDIO_FRAME_SIZE
    );

    // 3. GCC-PHAT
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
    *result = doa_classify(
        &gcc_result,
        timestamp_ms
    );

    static unsigned int debug_count = 0;

    if (++debug_count % 10 == 0) {
        ESP_LOGI(
            "DEBUG",
            "L_RMS: %.6f | R_RMS: %.6f | "
            "VAD: %d | Lag: %d | Peak: %.4f | Valid: %d",
            vad.left_rms,
            vad.right_rms,
            (int)vad.active,
            gcc_result.lag,
            gcc_result.peak,
            (int)gcc_result.valid
        );
    }

    return ESP_OK;
}
