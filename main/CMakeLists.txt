idf_component_register(
    SRCS "directional-haptic.c"
    INCLUDE_DIRS "."
    REQUIRES audio_capture vad doa common esp_timer
    )
