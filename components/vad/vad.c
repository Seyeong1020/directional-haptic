#include "vad.h"
#include <math.h>

#define PCM_MAX 8388608.0f

float vad_calculate_rms(
    const int32_t *samples,
    size_t sample_count
)
{
    if (samples == NULL || sample_count == 0) {
        return 0.0f;
    }

    float mean = 0.0f;

    for (size_t i = 0; i < sample_count; i++) {
        mean += (float)samples[i] / PCM_MAX;
    }

    mean /= sample_count;

    float sum = 0.0f;

    for (size_t i = 0; i < sample_count; i++) {
        float normalized = (float)samples[i] / PCM_MAX;
        float centered = normalized - mean;

        sum += centered * centered;
    }

    return sqrtf(sum / sample_count);
}

vad_result_t vad_analyze(
    const int32_t *left,
    const int32_t *right,
    size_t sample_count
)
{
    vad_result_t result = {0};

    if (left == NULL || right == NULL ||
        sample_count == 0) {
        return result;
    }

    result.left_rms =
        vad_calculate_rms(left, sample_count);

    result.right_rms =
        vad_calculate_rms(right, sample_count);

    result.active =
        result.left_rms >= VAD_RMS_THRESHOLD ||
        result.right_rms >= VAD_RMS_THRESHOLD;

    return result;
}