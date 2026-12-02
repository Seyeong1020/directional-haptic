#ifndef AUDIO_DSP_H
#define AUDIO_DSP_H

#include "esp_err.h"
#include "direction_types.h"

esp_err_t audio_dsp_init(void);

esp_err_t audio_dsp_read(direction_result_t *result);

#endif