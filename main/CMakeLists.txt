idf_component_register(
    SRCS 
        "main.cpp"
    
    INCLUDE_DIRS
        "."
    
    PRIV_REQUIRES
        tft_display
        log
        heap
        esp_lcd
        esp_lcd_st7796
)
