import numpy as np

SAMPLE_RATE = 48000
FRAME_SIZE = 1024
MIC_DISTANCE = 0.10
SOUND_SPEED = 343.0

MAX_LAG = int(np.ceil(
    MIC_DISTANCE / SOUND_SPEED * SAMPLE_RATE
))


def gcc_phat(left, right):
    left = np.asarray(left, dtype=np.float64)
    right = np.asarray(right, dtype=np.float64)

    if len(left) != len(right) or len(left) == 0:
        raise ValueError("Invalid audio frame")

    left = left - np.mean(left)
    right = right - np.mean(right)

    if np.linalg.norm(left) == 0 or np.linalg.norm(right) == 0:
        return None

    # FFT
    nfft = 1 << (2 * len(left) - 1).bit_length()

    left_fft = np.fft.rfft(left, n=nfft)
    right_fft = np.fft.rfft(right, n=nfft)

    # Cross-Power Spectrum
    cross_power = right_fft * np.conj(left_fft)

    # PHAT normalization
    magnitude = np.abs(cross_power)

    cross_power /= np.maximum(magnitude, 1e-12)

    # IFFT
    correlation = np.fft.irfft(cross_power, n=nfft)

    # Search physically valid lags
    lags = np.arange(-MAX_LAG, MAX_LAG + 1)

    valid_correlation = correlation[lags % nfft]

    # Peak detection
    peak_index = np.argmax(valid_correlation)

    lag = int(lags[peak_index])

    # Convert samples to seconds
    tdoa = lag / SAMPLE_RATE

    return lag, tdoa

def delay_signal(signal, lag):
    result = np.zeros_like(signal)

    if lag > 0:
        result[lag:] = signal[:-lag]

    elif lag < 0:
        result[:lag] = signal[-lag:]

    else:
        result = signal.copy()

    return result


def test_gcc_phat():
    rng = np.random.default_rng(42)

    left = rng.normal(0, 1, FRAME_SIZE)

    test_cases = [
        -12, -8, -4, 0, 4, 8, 12
    ]

    for expected_lag in test_cases:
        right = delay_signal(left, expected_lag)

        lag, tdoa = gcc_phat(left, right)

        print(
            f"Expected: {expected_lag:3d}, "
            f"Estimated: {lag:3d}, "
            f"TDOA: {tdoa * 1e6:8.2f} us"
        )

        assert lag == expected_lag

    silence = np.zeros(FRAME_SIZE)
    assert gcc_phat(silence, silence) is None

    print("All GCC-PHAT tests passed!")


if __name__ == "__main__":
    test_gcc_phat()