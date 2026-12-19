#include "doa.h"
#include <math.h>

direction_result_t doa_classify(
    const gcc_phat_result_t *gcc_result,
    uint32_t timestamp_ms
)
{
    direction_result_t result = {
        .timestamp_ms = timestamp_ms,
        .direction = DIR_UNKNOWN,
        .confidence = 0.0f
    };

    if (gcc_result == NULL || !gcc_result->valid) {
        return result;
    }

    if (!isfinite(gcc_result->peak) ||
        gcc_result->peak < DOA_MIN_PEAK) {
        return result;
    }

    float lag = gcc_result->lag + gcc_result->lag_offset;

    if (!isfinite(lag) || lag < -GCC_MAX_LAG ||
        lag > GCC_MAX_LAG) {
        return result;
    }

    result.confidence =
        fminf(gcc_result->peak, 1.0f);

    if (lag > DOA_CENTER_THRESHOLD) {
        result.direction = DIR_LEFT;
    }
    else if (lag < -DOA_CENTER_THRESHOLD) {
        result.direction = DIR_RIGHT;
    }
    else {
        result.direction = DIR_CENTER;
    }

    return result;
}

const char *doa_direction_to_string(
    direction_t direction
)
{
    switch (direction) {
        case DIR_LEFT:
            return "LEFT";

        case DIR_CENTER:
            return "CENTER";

        case DIR_RIGHT:
            return "RIGHT";

        default:
            return "UNKNOWN";
    }
}
