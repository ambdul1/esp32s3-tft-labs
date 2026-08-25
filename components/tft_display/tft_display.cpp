#include "tft_display.hpp"

#include "esp_log.h"

namespace 
{
constexpr char TAG[] = "TFT_DISPLAY";
}

TftDisplay::TftDisplay() 
{
    ESP_LOGI(TAG, "Construction du driver TFT");
}

bool TftDisplay::init()
{
    ESP_LOGI(TAG, "Initialisation du driver TFT");

    return true;
}
