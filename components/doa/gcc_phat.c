#include "gcc_phat.h"
#include <math.h>

#define PI 3.14159265358979323846f
#define EPSILON 1e-12f
#define PCM_MAX 8388608.0f

typedef struct {
    float real;
    float imag;
} fft_complex_t;

static fft_complex_t left_fft[GCC_FFT_SIZE];
static fft_complex_t right_fft[GCC_FFT_SIZE];

static void fft(
    fft_complex_t *data,
    size_t n,
    bool inverse
)
{
    // Bit-reversal permutation
    for (size_t i = 1, j = 0; i < n; i++) {
        size_t bit = n >> 1;

        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }

        j ^= bit;

        if (i < j) {
            fft_complex_t temp = data[i];
            data[i] = data[j];
            data[j] = temp;
        }
    }

    // Radix-2 butterfly
    for (size_t len = 2; len <= n; len <<= 1) {
        float angle =
            (inverse ? 2.0f : -2.0f)
            * PI / (float)len;

        float wlen_real = cosf(angle);
        float wlen_imag = sinf(angle);

        for (size_t i = 0; i < n; i += len) {
            float w_real = 1.0f;
            float w_imag = 0.0f;

            for (size_t j = 0; j < len / 2; j++) {
                size_t a = i + j;
                size_t b = i + j + len / 2;

                fft_complex_t u = data[a];

                fft_complex_t v = {
                    .real =
                        data[b].real * w_real
                        - data[b].imag * w_imag,

                    .imag =
                        data[b].real * w_imag
                        + data[b].imag * w_real
                };

                data[a].real = u.real + v.real;
                data[a].imag = u.imag + v.imag;

                data[b].real = u.real - v.real;
                data[b].imag = u.imag - v.imag;

                float next_real =
                    w_real * wlen_real
                    - w_imag * wlen_imag;

                float next_imag =
                    w_real * wlen_imag
                    + w_imag * wlen_real;

                w_real = next_real;
                w_imag = next_imag;
            }
        }
    }

    // IFFT normalization
    if (inverse) {
        for (size_t i = 0; i < n; i++) {
            data[i].real /= (float)n;
            data[i].imag /= (float)n;
        }
    }
}

gcc_phat_result_t gcc_phat_estimate(
    const int32_t *left,
    const int32_t *right,
    size_t sample_count
)
{
    gcc_phat_result_t result = {0};

    if (left == NULL || right == NULL ||
        sample_count != GCC_FRAME_SIZE) {
        return result;
    }

    // 1. Calculate DC offset
    float left_mean = 0.0f;
    float right_mean = 0.0f;

    for (size_t i = 0; i < sample_count; i++) {
        left_mean += (float)left[i] / PCM_MAX;
        right_mean += (float)right[i] / PCM_MAX;
    }

    left_mean /= (float)sample_count;
    right_mean /= (float)sample_count;

    // 2. Remove DC offset and zero padding
    float left_energy = 0.0f;
    float right_energy = 0.0f;

    for (size_t i = 0; i < GCC_FFT_SIZE; i++) {
        left_fft[i] = (fft_complex_t){0};
        right_fft[i] = (fft_complex_t){0};

        if (i < sample_count) {
            left_fft[i].real =
                (float)left[i] / PCM_MAX - left_mean;

            right_fft[i].real =
                (float)right[i] / PCM_MAX - right_mean;

            left_energy +=
                left_fft[i].real * left_fft[i].real;

            right_energy +=
                right_fft[i].real * right_fft[i].real;
        }
    }

    if (left_energy <= EPSILON ||
        right_energy <= EPSILON) {
        return result;
    }

    // 3. FFT
    fft(left_fft, GCC_FFT_SIZE, false);
    fft(right_fft, GCC_FFT_SIZE, false);

    // 4. Cross-Power Spectrum and PHAT
    for (size_t i = 0; i < GCC_FFT_SIZE; i++) {
        float lr = left_fft[i].real;
        float li = left_fft[i].imag;

        float rr = right_fft[i].real;
        float ri = right_fft[i].imag;

        // Right FFT * conjugate(Left FFT)
        float real = rr * lr + ri * li;
        float imag = ri * lr - rr * li;

        float magnitude =
            sqrtf(real * real + imag * imag);

        float denominator =
            fmaxf(magnitude, EPSILON);

        left_fft[i].real = real / denominator;
        left_fft[i].imag = imag / denominator;
    }

    // 5. IFFT
    fft(left_fft, GCC_FFT_SIZE, true);

    // 6. Peak detection
    float max_peak = -INFINITY;
    int best_lag = 0;

    for (int lag = -GCC_MAX_LAG;
         lag <= GCC_MAX_LAG;
         lag++) {

        int index = lag >= 0
            ? lag
            : GCC_FFT_SIZE + lag;

        float correlation = left_fft[index].real;

        if (correlation > max_peak) {
            max_peak = correlation;
            best_lag = lag;
        }
    }

    if (!isfinite(max_peak) || max_peak <= 0.0f) {
        return result;
    }

    // Fit a parabola through the peak and its immediate neighbors.
    if (best_lag > -GCC_MAX_LAG && best_lag < GCC_MAX_LAG) {
        size_t peak = (GCC_FFT_SIZE + best_lag) % GCC_FFT_SIZE;
        float before = left_fft[(peak + GCC_FFT_SIZE - 1) % GCC_FFT_SIZE].real;
        float after = left_fft[(peak + 1) % GCC_FFT_SIZE].real;
        float curvature = 2.0f * max_peak - before - after;
        if (curvature > EPSILON) {
            result.lag_offset = 0.5f * (after - before) / curvature;
        }
    }

    // 7. Return TDOA
    result.lag = best_lag;
    result.tdoa =
        (best_lag + result.lag_offset) / GCC_SAMPLE_RATE;

    result.peak = max_peak;
    result.valid = true;

    return result;
}
