#ifndef GCC_PHAT_H
#define GCC_PHAT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define GCC_SAMPLE_RATE 48000
#define GCC_FRAME_SIZE 1024
#define GCC_FFT_SIZE 2048
#define GCC_MAX_LAG 14

typedef struct {
    int lag;
    float tdoa;
    float peak;
    bool valid;
    float lag_offset;  /* Fractional offset from lag, in samples. */
} gcc_phat_result_t;

gcc_phat_result_t gcc_phat_estimate(
    const int32_t *left,
    const int32_t *right,
    size_t sample_count
);

#endif
