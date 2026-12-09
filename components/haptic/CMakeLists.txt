idf_component_register(SRCS "haptic.c"
                       INCLUDE_DIRS "."
                       REQUIRES common logger
                       PRIV_REQUIRES driver esp_timer freertos esp_driver_ledc)
