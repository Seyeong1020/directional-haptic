#include <stdio.h>
#include <assert.h>
#include "doa.h"

static void test_direction(
    float lag,
    float peak,
    bool valid,
    direction_t expected
)
{
    gcc_phat_result_t gcc_result = {
        .lag = (int)lag,
        .lag_offset = lag - (int)lag,
        .tdoa = (float)lag / GCC_SAMPLE_RATE,
        .peak = peak,
        .valid = valid
    };

    direction_result_t result =
        doa_classify(&gcc_result, 1000);

    printf(
        "Lag: %5.2f, Peak: %.2f, Direction: %s\n",
        lag,
        peak,
        doa_direction_to_string(result.direction)
    );

    assert(result.direction == expected);
    assert(result.timestamp_ms == 1000);
}

int main(void)
{
    // LEFT
    test_direction(8, 0.9f, true, DIR_LEFT);
    test_direction(4, 0.9f, true, DIR_LEFT);
    test_direction(0.4f, 0.9f, true, DIR_LEFT);

    // CENTER
    test_direction(0.2f, 0.9f, true, DIR_CENTER);
    test_direction(0, 0.9f, true, DIR_CENTER);
    test_direction(-0.2f, 0.9f, true, DIR_CENTER);

    // RIGHT
    test_direction(-0.4f, 0.9f, true, DIR_RIGHT);
    test_direction(-4, 0.9f, true, DIR_RIGHT);
    test_direction(-8, 0.9f, true, DIR_RIGHT);

    // UNKNOWN
    test_direction(8, 0.01f, true, DIR_UNKNOWN);
    test_direction(8, 0.9f, false, DIR_UNKNOWN);
    test_direction(20, 0.9f, true, DIR_UNKNOWN);

    direction_result_t silence =
        doa_classify(NULL, 1000);

    assert(silence.direction == DIR_UNKNOWN);

    printf("All DOA tests passed!\n");

    return 0;
}