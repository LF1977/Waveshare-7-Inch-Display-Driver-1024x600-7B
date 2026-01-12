#pragma once
#include <cstdint>

#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

class RgbLcdDriver
{
public:
    static constexpr int H_RES = 1024;
    static constexpr int V_RES = 600;

    using color_t = uint16_t; // RGB565

    bool init();

    color_t* backBuffer();
    color_t* frontBuffer();

    void swapBuffers();        // VSYNC-synchron
    void clear(color_t color);

    void backlightOn();
    void backlightOff();

private:
    static bool vsyncCallback(esp_lcd_panel_handle_t panel,
                              const esp_lcd_rgb_panel_event_data_t* edata,
                              void* user_ctx);

    esp_lcd_panel_handle_t panel_ = nullptr;

    color_t* fb1_   = nullptr;
    color_t* fb2_   = nullptr;
    color_t* front_ = nullptr;
    color_t* back_  = nullptr;

    SemaphoreHandle_t vsyncSem_  = nullptr;
    SemaphoreHandle_t drawMutex_ = nullptr;
};
