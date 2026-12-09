#include "audio_capture.h"
#include "driver/i2s_std.h"
#include "esp_log.h"
#include "driver/gpio.h"

#define I2S_BCLK_PIN 7
#define I2S_WS_PIN   8
#define I2S_SD_PIN   6

static i2s_chan_handle_t rx_handle = NULL;

esp_err_t audio_capture_init(void)
{
    i2s_chan_config_t chan_cfg =
        I2S_CHANNEL_DEFAULT_CONFIG(
            I2S_NUM_AUTO,
            I2S_ROLE_MASTER
        );

    ESP_ERROR_CHECK(
        i2s_new_channel(&chan_cfg, NULL, &rx_handle)
    );

    i2s_std_config_t std_cfg = {
        .clk_cfg =
            I2S_STD_CLK_DEFAULT_CONFIG(AUDIO_SAMPLE_RATE),

        .slot_cfg =
            I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(
                I2S_DATA_BIT_WIDTH_32BIT,
                I2S_SLOT_MODE_STEREO
            ),

        .gpio_cfg = {
            .mclk = I2S_GPIO_UNUSED,
            .bclk = I2S_BCLK_PIN,
            .ws = I2S_WS_PIN,
            .dout = I2S_GPIO_UNUSED,
            .din = I2S_SD_PIN,

            .invert_flags = {
                .mclk_inv = false,
                .bclk_inv = false,
                .ws_inv = false
            }
        }
    };

    ESP_ERROR_CHECK(
        i2s_channel_init_std_mode(rx_handle, &std_cfg)
    );

    return i2s_channel_enable(rx_handle);
}

esp_err_t audio_capture_read(
    int32_t *left,
    int32_t *right,
    size_t sample_count
)
{
    static int32_t rx_buffer[AUDIO_FRAME_SIZE * 2];
    size_t bytes_read = 0;

    if (left == NULL || right == NULL ||
        sample_count == 0 ||
        sample_count > AUDIO_FRAME_SIZE) {
        return ESP_ERR_INVALID_ARG;
    }

    size_t bytes_to_read =
        sample_count * 2 * sizeof(int32_t);

    esp_err_t ret = i2s_channel_read(
        rx_handle,
        rx_buffer,
        bytes_to_read,
        &bytes_read,
        1000
    );

    if (ret != ESP_OK) {
        return ret;
    }

    if (bytes_read != bytes_to_read) {
        return ESP_ERR_INVALID_SIZE;
    }

    for (size_t i = 0; i < sample_count; i++) {
        left[i] = rx_buffer[2 * i] >> 8;
        right[i] = rx_buffer[2 * i + 1] >> 8;
    }

    static unsigned int count = 0;

    if (++count % 10 == 0 && sample_count >= 4) {
        ESP_LOGI(
            "RAW",
            "L: %ld %ld %ld %ld | R: %ld %ld %ld %ld",
            (long)left[0],
            (long)left[1],
            (long)left[2],
            (long)left[3],
            (long)right[0],
            (long)right[1],
            (long)right[2],
            (long)right[3]
        );

        int high = 0;
        int low = 0;

        for (int i = 0; i < 10000; i++) {
            if (gpio_get_level(I2S_SD_PIN)) {
                high++;
            } else {
                low++;
            }
        }

        ESP_LOGI("MIC_SD", "HIGH: %d | LOW: %d", high, low);
    }
    return ESP_OK;
}
