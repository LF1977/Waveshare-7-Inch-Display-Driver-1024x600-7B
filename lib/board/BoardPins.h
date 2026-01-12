#pragma once
#include "driver/gpio.h"

namespace BoardPins {

    // I2C
    static constexpr gpio_num_t I2C_SDA = GPIO_NUM_8;
    static constexpr gpio_num_t I2C_SCL = GPIO_NUM_9;

    // Touch
    static constexpr gpio_num_t TOUCH_INT = GPIO_NUM_4;
    static constexpr gpio_num_t TOUCH_RST = GPIO_NUM_NC;

    // IO-Expander mapping
    static constexpr uint8_t IO_TOUCH_RST = 1;
    static constexpr uint8_t IO_BACKLIGHT = 2;
    static constexpr uint8_t IO_LCD_RST   = 3;

    // LCD Control Pins (Waveshare)
    static constexpr int LCD_HSYNC = 46;
    static constexpr int LCD_VSYNC = 3;
    static constexpr int LCD_DE    = 5;
    static constexpr int LCD_PCLK  = 7;
    static constexpr int LCD_DISP  = -1; // Waveshare nutzt DISP nicht

    // LCD Data Pins (Waveshare)
    static constexpr int LCD_DATA0  = 14;
    static constexpr int LCD_DATA1  = 38;
    static constexpr int LCD_DATA2  = 18;
    static constexpr int LCD_DATA3  = 17;
    static constexpr int LCD_DATA4  = 10;

    static constexpr int LCD_DATA5  = 39;
    static constexpr int LCD_DATA6  = 0;
    static constexpr int LCD_DATA7  = 45;
    static constexpr int LCD_DATA8  = 48;
    static constexpr int LCD_DATA9  = 47;
    static constexpr int LCD_DATA10 = 21;

    static constexpr int LCD_DATA11 = 1;
    static constexpr int LCD_DATA12 = 2;
    static constexpr int LCD_DATA13 = 42;
    static constexpr int LCD_DATA14 = 41;
    static constexpr int LCD_DATA15 = 40;

    inline void init() {}
}
