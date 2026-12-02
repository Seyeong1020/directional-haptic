#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include "gcc_phat.h"

static int32_t left[GCC_FRAME_SIZE];
static int32_t right[GCC_FRAME_SIZE];

static uint32_t seed = 42;

static void generate_signal(void)
{
    for (int i = 0; i < GCC_FRAME_SIZE; i++) {
        seed = seed * 1664525u + 1013904223u;

        left[i] =
            (int32_t)(seed >> 8) - 8388608;
    }
}

static void delay_signal(int lag)
{
    for (int i = 0; i < GCC_FRAME_SIZE; i++) {
        int source = i - lag;

        if (source >= 0 &&
            source < GCC_FRAME_SIZE) {

            right[i] = left[source];

        } else {
            right[i] = 0;
        }
    }
}

int main(void)
{
    generate_signal();

    int test_cases[] = {
        -14, -12, -8, -4, 0, 4, 8, 12, 14
    };

    size_t count =
        sizeof(test_cases) / sizeof(test_cases[0]);

    for (size_t i = 0; i < count; i++) {
        int expected = test_cases[i];

        delay_signal(expected);

        gcc_phat_result_t result =
            gcc_phat_estimate(
                left,
                right,
                GCC_FRAME_SIZE
            );

        printf(
            "Expected: %3d, Estimated: %3d, "
            "TDOA: %8.2f us, Peak: %.4f\n",
            expected,
            result.lag,
            result.tdoa * 1000000.0f,
            result.peak
        );

        assert(result.valid);
        assert(result.lag == expected);
    }

    // Silence test
    static int32_t silence[GCC_FRAME_SIZE];

    gcc_phat_result_t silent_result =
        gcc_phat_estimate(
            silence,
            silence,
            GCC_FRAME_SIZE
        );

    assert(!silent_result.valid);

    printf("All GCC-PHAT C tests passed!\n");

    return 0;
}