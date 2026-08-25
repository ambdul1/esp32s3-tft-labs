#include "tft_display.hpp"

#include "driver/gpio.h"
#include "tft_display.hpp"

#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "driver/spi_master.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_st7796.h"
#include "esp_log.h"

#include <cstdint>
#include "esp_heap_caps.h"
#include "driver/spi_master.h"
#include "esp_lcd_io_spi.h"
#include "esp_lcd_st7796.h"
#include "esp_log.h"
#include <cstdint>

void DmaBufferDeleter::operator()(
        std::uint16_t* pointer
        ) const noexcept 
{
    heap_caps_free(pointer);
}

namespace
{
constexpr char TAG[] = "TFT_DISPLAY";

constexpr int LCD_WIDTH = 320;
constexpr int LCD_HEIGHT = 480;
constexpr int LCD_BITS_PER_PIXEL = 16;
constexpr int LCD_SPI_FREQUENCY_HZ = 20 * 1000 * 1000;


}

TftDisplay::TftDisplay(Tftpins pins)
    : pins_(pins)
{
    ESP_LOGI(TAG, "Construction du driver TFT");
}

TftDisplay::~TftDisplay()
{
    if (panel_handle_ != nullptr)
    {
        esp_lcd_panel_del(panel_handle_);
        panel_handle_ = nullptr;
    }

    if (io_handle_ != nullptr)
    {
        esp_lcd_panel_io_del(io_handle_);
        io_handle_ = nullptr;
    }

    if (spi_bus_initialized_)
    {
        spi_bus_free(SPI3_HOST);
        spi_bus_initialized_ = false;
    }

    ESP_LOGI(TAG, "Destruction du driver TFT");
}

esp_err_t TftDisplay::init()
{
    ESP_LOGI(TAG, "Initialisation du bus SPI");

    spi_bus_config_t bus_config{};

    bus_config.mosi_io_num = pins_.mosi;
    bus_config.miso_io_num = pins_.miso;
    bus_config.sclk_io_num = pins_.sclk;
    bus_config.quadwp_io_num = -1;
    bus_config.quadhd_io_num = -1;
    bus_config.max_transfer_sz =
        LCD_WIDTH * 40 * (LCD_BITS_PER_PIXEL / 8);

    esp_err_t result = spi_bus_initialize(
        SPI3_HOST,
        &bus_config,
        SPI_DMA_CH_AUTO
    );

    if (result != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Echec spi_bus_initialize: %s",
            esp_err_to_name(result)
        );

        return result;
    }

    spi_bus_initialized_ = true;

    ESP_LOGI(TAG, "Creation de l'interface LCD SPI");

    esp_lcd_panel_io_spi_config_t io_config{};

    io_config.cs_gpio_num = pins_.cs;
    io_config.dc_gpio_num = pins_.dc;
    io_config.pclk_hz = LCD_SPI_FREQUENCY_HZ;
    io_config.lcd_cmd_bits = 8;
    io_config.lcd_param_bits = 8;
    io_config.spi_mode = 0;
    io_config.trans_queue_depth = 1;

    result = esp_lcd_new_panel_io_spi(
        static_cast<esp_lcd_spi_bus_handle_t>(SPI3_HOST),
        &io_config,
        &io_handle_
    );

    if (result != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Echec esp_lcd_new_panel_io_spi: %s",
            esp_err_to_name(result)
        );

        return result;
    }

    ESP_LOGI(TAG, "Installation du driver ST7796");

    esp_lcd_panel_dev_config_t panel_config{};

    panel_config.reset_gpio_num = pins_.rst;
    panel_config.rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB;
    panel_config.bits_per_pixel = LCD_BITS_PER_PIXEL;

    result = esp_lcd_new_panel_st7796(
        io_handle_,
        &panel_config,
        &panel_handle_
    );

    if (result != ESP_OK)
    {
        ESP_LOGE(
            TAG,
            "Echec esp_lcd_new_panel_st7796: %s",
            esp_err_to_name(result)
        );

        return result;
    }

    ESP_LOGI(TAG, "Reset du panneau TFT");

    result = esp_lcd_panel_reset(panel_handle_);

    if (result != ESP_OK)
    {
        return result;
    }

    ESP_LOGI(TAG, "Initialisation du panneau TFT");

    result = esp_lcd_panel_init(panel_handle_);

    if (result != ESP_OK)
    {
        return result;
    }

    ESP_LOGI(TAG, "Activation de l'affichage");

    result = esp_lcd_panel_disp_on_off(
        panel_handle_,
        true
    );

    if (result != ESP_OK)
    {
        return result;
    }

    if (pins_.bl != GPIO_NUM_NC)
    {
        gpio_config_t bl_config{};

        bl_config.pin_bit_mask = 1ULL << pins_.bl;
        bl_config.mode = GPIO_MODE_OUTPUT;
        bl_config.pull_up_en = GPIO_PULLUP_DISABLE;
        bl_config.pull_down_en = GPIO_PULLDOWN_DISABLE;
        bl_config.intr_type = GPIO_INTR_DISABLE;

        result = gpio_config(&bl_config);

        if (result != ESP_OK)
        {
            ESP_LOGE(
                TAG,
                "Erreur configuration BL: %s",
                esp_err_to_name(result)
            );

        return result;
    }

    gpio_set_level(pins_.bl, 1);

    ESP_LOGI(TAG, "Retroéclairage active");
}

    ESP_LOGI(TAG, "TFT ST7796 initialise avec succes");

    return ESP_OK;
}
esp_err_t TftDisplay::fill_screen(std::uint16_t color)
{
    constexpr int STRIP_HEIGHT = 40;

    constexpr std::size_t PIXEL_COUNT =
        LCD_WIDTH * STRIP_HEIGHT;

    if (line_buffer_ == nullptr)
    {
        auto* raw_buffer =
            static_cast<std::uint16_t*>(
                heap_caps_malloc(
                    PIXEL_COUNT * sizeof(std::uint16_t),
                    MALLOC_CAP_DMA
                )
            );

        if (raw_buffer == nullptr)
        {
            ESP_LOGE(
                TAG,
                "Impossible d'allouer le buffer DMA"
            );

            return ESP_ERR_NO_MEM;
        }

        line_buffer_.reset(raw_buffer);
    }

    for (std::size_t index = 0;
         index < PIXEL_COUNT;
         ++index)
    {
        line_buffer_[index] = color;
    }

    for (int y = 0; y < LCD_HEIGHT; y += STRIP_HEIGHT)
    {
        const int y_end =
            (y + STRIP_HEIGHT < LCD_HEIGHT)
                ? y + STRIP_HEIGHT
                : LCD_HEIGHT;

        const esp_err_t result =
            esp_lcd_panel_draw_bitmap(
                panel_handle_,
                0,
                y,
                LCD_WIDTH,
                y_end,
                line_buffer_.get()
            );

        if (result != ESP_OK)
        {
            ESP_LOGE(
                TAG,
                "Erreur dessin ligne %d: %s",
                y,
                esp_err_to_name(result)
            );

            return result;
        }
    }

    return ESP_OK;
}
esp_err_t TftDisplay::fill_rect(
    int x,
    int y,
    int width,
    int height,
    std::uint16_t color
)
{
    constexpr int STRIP_HEIGHT = 40;

    if (panel_handle_ == nullptr)
    {
        return ESP_ERR_INVALID_STATE;
    }

    if (x < 0 ||
        y < 0 ||
        width <= 0 ||
        height <= 0 ||
        x + width > LCD_WIDTH ||
        y + height > LCD_HEIGHT)
    {
        ESP_LOGE(TAG, "Rectangle hors des limites de l'ecran");
        return ESP_ERR_INVALID_ARG;
    }

    constexpr std::size_t PIXEL_COUNT =
        LCD_WIDTH * STRIP_HEIGHT;

    if (line_buffer_ == nullptr)
    {
        auto* raw_buffer =
            static_cast<std::uint16_t*>(
                heap_caps_malloc(
                    PIXEL_COUNT * sizeof(std::uint16_t),
                    MALLOC_CAP_DMA
                )
            );

        if (raw_buffer == nullptr)
        {
            ESP_LOGE(TAG, "Impossible d'allouer le buffer DMA");
            return ESP_ERR_NO_MEM;
        }

        line_buffer_.reset(raw_buffer);
    }

    for (int current_y = 0;
         current_y < height;
         current_y += STRIP_HEIGHT)
    {
        const int current_height =
            (current_y + STRIP_HEIGHT < height)
                ? STRIP_HEIGHT
                : height - current_y;

        const std::size_t pixels_to_fill =
            static_cast<std::size_t>(width) *
            static_cast<std::size_t>(current_height);

        for (std::size_t index = 0;
             index < pixels_to_fill;
             ++index)
        {
            line_buffer_[index] = color;
        }

        const esp_err_t result =
            esp_lcd_panel_draw_bitmap(
                panel_handle_,
                x,
                y + current_y,
                x + width,
                y + current_y + current_height,
                line_buffer_.get()
            );

        if (result != ESP_OK)
        {
            ESP_LOGE(
                TAG,
                "Erreur dessin rectangle: %s",
                esp_err_to_name(result)
            );

            return result;
        }
    }

    return ESP_OK;
}
