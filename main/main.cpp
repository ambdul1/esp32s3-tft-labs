#include "esp_log.h"
#include "tft_display.hpp"

namespace 
{
constexpr char TAG[] = "MAIN";
}

extern "C" void app_main() {
    ESP_LOGI(TAG, "Demarrage du projet TFT");

    TftDisplay display;

    if (!display.init())
    {
        ESP_LOGI(TAG, "Echec de L\'initialisation du TFT");
        return;
    }
    ESP_LOGI(TAG, "Driver TFT initialise avec succes");
};
