#pragma once


#include "esp_err.h"
#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_types.h"
#include "driver/gpio.h"
#include "soc/gpio_num.h"

#include <cstdint>
#include <memory>

struct Tftpins
{
    gpio_num_t mosi;
    gpio_num_t sclk;
    gpio_num_t miso;
    gpio_num_t cs;
    gpio_num_t dc;
    gpio_num_t rst;
    gpio_num_t bl;
};

struct DmaBufferDeleter
{
    void operator()(std::uint16_t* pointer) const noexcept;
};

using PixelBuffer = std::unique_ptr<std::uint16_t[], DmaBufferDeleter>;

class TftDisplay
{
    public:

        explicit TftDisplay(Tftpins pins);

        ~TftDisplay();

        TftDisplay(const TftDisplay&) = delete;
        TftDisplay& operator=(const TftDisplay&) = delete;

        esp_err_t init();
        esp_err_t fill_screen(std::uint16_t color);

esp_err_t fill_rect(
    int x,
    int y,
    int width,
    int height,
    std::uint16_t color
);

    private:
        Tftpins pins_;

        esp_lcd_panel_io_handle_t io_handle_{nullptr};
        esp_lcd_panel_handle_t panel_handle_{nullptr};

        bool spi_bus_initialized_{false};

        PixelBuffer line_buffer_{nullptr};
};
