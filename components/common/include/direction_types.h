#ifndef DIRECTION_TYPES_H
#define DIRECTION_TYPES_H

#include <stdint.h>

typedef enum {
    DIR_UNKNOWN = 0,
    DIR_LEFT,
    DIR_CENTER,
    DIR_RIGHT
} direction_t;

typedef struct {
    uint32_t timestamp_ms;
    direction_t direction;
    float confidence;
} direction_result_t;

#endif