#ifndef VAD_H
#define VAD_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define VAD_RMS_THRESHOLD 0.003f

typedef struct {
    float left_rms;
    float right_rms;
    bool active;
} vad_result_t;

float vad_calculate_rms(
    const int32_t *samples,
    size_t sample_count
);

vad_result_t vad_analyze(
    const int32_t *left,
    const int32_t *right,
    size_t sample_count
);

#endif