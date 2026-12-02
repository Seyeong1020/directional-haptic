#include <stdio.h>
#include <stdint.h>
#include <assert.h>
#include <string.h>

#include "vad.h"
#include "gcc_phat.h"
#include "doa.h"

static int32_t left[GCC_FRAME_SIZE];
static int32_t right[GCC_FRAME_SIZE];

static uint32_t seed = 42;

// Generate synthetic audio
static void generate_signal(void)
{
    for (int i = 0; i < GCC_FRAME_SIZE; i++) {
        seed = seed * 1664525u + 1013904223u;

        left[i] =
            (int32_t)(seed >> 8) / 8 - 1048576;
    }
}

// Generate delayed right channel
static void delay_signal(int lag)
{
    for (int i = 0; i < GCC_FRAME_SIZE; i++) {
        int source = i - lag;

        if (source >= 0 && source < GCC_FRAME_SIZE) {
            right[i] = left[source];
        } else {
            right[i] = 0;
        }
    }
}

// Test entire DSP pipeline
static void test_pipeline(
    const char *name,
    direction_t expected
)
{
    vad_result_t vad = vad_analyze(
        left,
        right,
        GCC_FRAME_SIZE
    );

    gcc_phat_result_t gcc_result = {0};

    if (vad.active) {
        gcc_result = gcc_phat_estimate(
            left,
            right,
            GCC_FRAME_SIZE
        );
    }

    direction_result_t result =
        doa_classify(&gcc_result, 1000);

    printf(
        "%-20s | VAD: %s | Lag: %3d | "
        "Peak: %.3f | Expected: %-7s | Result: %s\n",
        name,
        vad.active ? "YES" : "NO",
        gcc_result.lag,
        gcc_result.peak,
        doa_direction_to_string(expected),
        doa_direction_to_string(result.direction)
    );

    assert(result.direction == expected);
}

int main(void)
{
    // 1. Silence
    memset(left, 0, sizeof(left));
    memset(right, 0, sizeof(right));

    test_pipeline("Silence", DIR_UNKNOWN);

    // 2. Low-level noise
    for (int i = 0; i < GCC_FRAME_SIZE; i++) {
        left[i] = i % 2 ? 100 : -100;
        right[i] = i % 2 ? -100 : 100;
    }

    test_pipeline("Low noise", DIR_UNKNOWN);

    // 3. LEFT
    generate_signal();

    delay_signal(8);
    test_pipeline("Left +8", DIR_LEFT);

    delay_signal(12);
    test_pipeline("Left +12", DIR_LEFT);

    // 4. CENTER
    delay_signal(0);
    test_pipeline("Center", DIR_CENTER);

    // 5. RIGHT
    delay_signal(-8);
    test_pipeline("Right -8", DIR_RIGHT);

    delay_signal(-12);
    test_pipeline("Right -12", DIR_RIGHT);

    // 6. One silent microphone
    memset(right, 0, sizeof(right));

    test_pipeline("One silent mic", DIR_UNKNOWN);

    // 7. DC offset
    generate_signal();
    delay_signal(8);

    for (int i = 0; i < GCC_FRAME_SIZE; i++) {
        left[i] += 200000;
        right[i] -= 100000;
    }

    test_pipeline("DC offset", DIR_LEFT);

    printf("\nAll pipeline tests passed!\n");

    return 0;
}