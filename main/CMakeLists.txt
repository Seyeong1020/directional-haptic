idf_component_register(SRCS "app_main.c" "mock_direction.c"
                       INCLUDE_DIRS "."
                       REQUIRES audio_dsp common direction_filter haptic logger
                       PRIV_REQUIRES esp_driver_gpio esp_timer freertos)
