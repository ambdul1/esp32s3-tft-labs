#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "esp_err.h"
#include "esp_log.h"
#include "soc/gpio_num.h"
#include "tft_display.hpp"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

namespace 
{
constexpr char TAG[] = "MAIN";
}

extern "C" void app_main() {
    ESP_LOGI(TAG, "Demarrage du projet TFT");

    Tftpins pins{};

    pins.mosi = GPIO_NUM_11;
    pins.sclk = GPIO_NUM_12;
    pins.miso = GPIO_NUM_NC;
    pins.cs = GPIO_NUM_10;
    pins.dc = GPIO_NUM_9;
    pins.rst = GPIO_NUM_8;
    pins.bl = GPIO_NUM_7;

    TftDisplay display(pins);

    const esp_err_t result = display.init();

    if (result != ESP_OK)
    {
        ESP_LOGE(
                TAG,
                "Echec de l'initialisation TFT: %s",
                esp_err_to_name(result)
        );
display.fill_screen(0x0000); // écran noir

const esp_err_t rectangle_result =
    display.fill_rect(
        20,
        20,
        120,
        80,
        0xF800
    );

if (rectangle_result != ESP_OK)
{
    ESP_LOGE(
        TAG,
        "Echec du rectangle: %s",
        esp_err_to_name(rectangle_result)
    );
}

display.fill_rect(
    20,     // x
    20,     // y
    120,    // largeur
    80,     // hauteur
    0xF800  // rouge
);
        return;
    }
    ESP_LOGI(TAG, "TFT pret");

constexpr std::array<std::uint16_t, 5> colors{
    0xF800, // rouge
    0x07E0, // vert
    0x001F, // bleu
    0xFFFF, // blanc
    0x0000  // noir
};

std::size_t color_index = 0;

while (true)
{
    const esp_err_t draw_result =
        display.fill_screen(colors[color_index]);

    if (draw_result != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Echec du dessin: %s",
            esp_err_to_name(draw_result)
        );

        return;
    }

    ESP_LOGI(TAG, "Couleur affichee: %zu", color_index);

    color_index =
        (color_index + 1) % colors.size();

    vTaskDelay(pdMS_TO_TICKS(2000));
}
    const esp_err_t draw_result =
    display.fill_screen(0xF800);

    if (draw_result != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Echec du dessin: %s",
            esp_err_to_name(draw_result)
        );
    }
    else
    {
        ESP_LOGI(TAG, "Ecran rempli en rouge");
    }

    while (true) 
    {
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
};
