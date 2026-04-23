idf_component_register(SRCS "main.c" "practica.c"
                       PRIV_REQUIRES esp_driver_gpio esp_driver_ledc esp_timer esp_adc
                       INCLUDE_DIRS "")
