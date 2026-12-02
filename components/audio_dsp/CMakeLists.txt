idf_component_register(
    SRCS "audio_dsp.c"
    INCLUDE_DIRS "include"
    REQUIRES common
    PRIV_REQUIRES audio_capture vad doa esp_timer
)