#ifndef DOA_H
#define DOA_H

#include "gcc_phat.h"
#include "direction_types.h"

#define DOA_CENTER_THRESHOLD 0.30f
#define DOA_MIN_PEAK 0.15f

direction_result_t doa_classify(
    const gcc_phat_result_t *gcc_result,
    uint32_t timestamp_ms
);

const char *doa_direction_to_string(
    direction_t direction
);

#endif
