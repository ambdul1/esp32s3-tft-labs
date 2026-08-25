idf_component_register(
    SRCS
        "tft_display.cpp"

    INCLUDE_DIRS
        "include"

    REQUIRES
        esp_lcd
        esp_driver_gpio

    PRIV_REQUIRES
        esp_lcd_st7796
        esp_driver_spi
        heap
        log
)
