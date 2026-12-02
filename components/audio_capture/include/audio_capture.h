#ifndef AUDIO_CAPTURE_H
#define AUDIO_CAPTURE_H

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#define AUDIO_SAMPLE_RATE 48000
#define AUDIO_FRAME_SIZE 1024

esp_err_t audio_capture_init(void);

esp_err_t audio_capture_read(
    int32_t *left,
    int32_t *right,
    size_t sample_count
);

#endif