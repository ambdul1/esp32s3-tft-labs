idf_component_register(
    SRCS
        "tft_display.cpp"

    INCLUDE_DIRS
        "include"

    PRIV_REQUIRES
        esp_lcd
        esp_lcd_st7796
        log
)
