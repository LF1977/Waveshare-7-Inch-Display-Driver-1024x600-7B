#include "RgbLcdDriver.h"

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "esp_log.h"
#include "esp_wifi.h"
#include "esp_pm.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_heap_caps.h"

#include "IOExtension.h"
#include "BoardPins.h"
#include <cstring>

static const char* TAG = "RgbLcdDriver";

/* ================= VSYNC CALLBACK ================= */

bool RgbLcdDriver::vsyncCallback(esp_lcd_panel_handle_t,
                                 const esp_lcd_rgb_panel_event_data_t*,
                                 void* user_ctx)
{
    auto* self = static_cast<RgbLcdDriver*>(user_ctx);
    if (!self || !self->vsyncSem_) {
        return false;
    }

    BaseType_t high = pdFALSE;
    xSemaphoreGiveFromISR(self->vsyncSem_, &high);
    return high == pdTRUE;
}

/* ================= INIT ================= */

// DEBUG
bool RgbLcdDriver::init()
{
    ESP_LOGI(TAG, "init(): start");

    vsyncSem_  = xSemaphoreCreateBinary();
    drawMutex_ = xSemaphoreCreateMutex();

    if (!vsyncSem_ || !drawMutex_) {
        ESP_LOGE(TAG, "init(): Failed to create semaphores/mutex");
        return false;
    }
    ESP_LOGI(TAG, "init(): semaphores created");

    // LCD Reset über IO-Expander
    IOExt.writePin(BoardPins::IO_LCD_RST, false);
    vTaskDelay(pdMS_TO_TICKS(20));
    IOExt.writePin(BoardPins::IO_LCD_RST, true);
    vTaskDelay(pdMS_TO_TICKS(20));
    ESP_LOGI(TAG, "init(): LCD reset done");

    // Panel-Config
    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;

    cfg.timings.pclk_hz = 24 * 1000 * 1000;
    cfg.timings.h_res   = H_RES;
    cfg.timings.v_res   = V_RES;

    cfg.timings.hsync_pulse_width = 162;
    cfg.timings.hsync_back_porch  = 152;
    cfg.timings.hsync_front_porch = 48;

    cfg.timings.vsync_pulse_width = 45;
    cfg.timings.vsync_back_porch  = 13;
    cfg.timings.vsync_front_porch = 3;

    cfg.timings.flags.pclk_active_neg = 1;

    cfg.data_width     = 16;
    cfg.bits_per_pixel = 16;
    cfg.num_fbs        = 2;

    // WICHTIG: erst mal keinen Bounce-Buffer, um RAM/Watchdog-Probleme auszuschließen
    cfg.bounce_buffer_size_px = 0;

    cfg.hsync_gpio_num = BoardPins::LCD_HSYNC;
    cfg.vsync_gpio_num = BoardPins::LCD_VSYNC;
    cfg.de_gpio_num    = BoardPins::LCD_DE;
    cfg.pclk_gpio_num  = BoardPins::LCD_PCLK;
    cfg.disp_gpio_num  = BoardPins::LCD_DISP;

    int pins[16] = {
        BoardPins::LCD_DATA0,  BoardPins::LCD_DATA1,
        BoardPins::LCD_DATA2,  BoardPins::LCD_DATA3,
        BoardPins::LCD_DATA4,  BoardPins::LCD_DATA5,
        BoardPins::LCD_DATA6,  BoardPins::LCD_DATA7,
        BoardPins::LCD_DATA8,  BoardPins::LCD_DATA9,
        BoardPins::LCD_DATA10, BoardPins::LCD_DATA11,
        BoardPins::LCD_DATA12, BoardPins::LCD_DATA13,
        BoardPins::LCD_DATA14, BoardPins::LCD_DATA15
    };
    memcpy(cfg.data_gpio_nums, pins, sizeof(pins));

    cfg.flags.fb_in_psram = 1;

    ESP_LOGI(TAG, "init(): calling esp_lcd_new_rgb_panel...");
    esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &panel_);
    ESP_LOGI(TAG, "init(): esp_lcd_new_rgb_panel returned %d", err);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_lcd_new_rgb_panel failed: %d", err);
        return false;
    }

    ESP_LOGI(TAG, "init(): calling esp_lcd_panel_init...");
    err = esp_lcd_panel_init(panel_);
    ESP_LOGI(TAG, "init(): esp_lcd_panel_init returned %d", err);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_lcd_panel_init failed: %d", err);
        return false;
    }

    ESP_LOGI(TAG, "init(): registering vsync callbacks...");
    esp_lcd_rgb_panel_event_callbacks_t cbs = {};
    cbs.on_vsync = &RgbLcdDriver::vsyncCallback;
    err = esp_lcd_rgb_panel_register_event_callbacks(panel_, &cbs, this);
    ESP_LOGI(TAG, "init(): register_event_callbacks returned %d", err);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "register_event_callbacks failed: %d", err);
        return false;
    }

    ESP_LOGI(TAG, "init(): get_frame_buffer...");
    err = esp_lcd_rgb_panel_get_frame_buffer(panel_, 2,
        reinterpret_cast<void**>(&fb1_),
        reinterpret_cast<void**>(&fb2_));
    ESP_LOGI(TAG, "init(): get_frame_buffer returned %d", err);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "get_frame_buffer failed: %d", err);
        return false;
    }

    front_ = fb1_;
    back_  = fb2_;

    ESP_LOGI(TAG, "init(): clearing framebuffers...");
    std::memset(front_, 0, H_RES * V_RES * sizeof(color_t));
    std::memset(back_,  0, H_RES * V_RES * sizeof(color_t));

    ESP_LOGI(TAG, "init(): initial draw_bitmap...");
    err = esp_lcd_panel_draw_bitmap(panel_, 0, 0, H_RES, V_RES, front_);
    ESP_LOGI(TAG, "init(): draw_bitmap returned %d", err);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "initial draw_bitmap failed: %d", err);
        return false;
    }

    ESP_LOGI(TAG, "init(): done, success");
    return true;
}




/*
bool RgbLcdDriver::init()
{
    ESP_LOGI(TAG, "Initializing RGB LCD driver...");

    vsyncSem_  = xSemaphoreCreateBinary();
    drawMutex_ = xSemaphoreCreateMutex();

    if (!vsyncSem_ || !drawMutex_) {
        ESP_LOGE(TAG, "Failed to create semaphores/mutex");
        return false;
    }

    // LCD Reset über IO-Expander
    IOExt.writePin(BoardPins::IO_LCD_RST, false);
    vTaskDelay(pdMS_TO_TICKS(20));
    IOExt.writePin(BoardPins::IO_LCD_RST, true);
    vTaskDelay(pdMS_TO_TICKS(20));

    esp_lcd_rgb_panel_config_t cfg = {};
    cfg.clk_src = LCD_CLK_SRC_DEFAULT;

    cfg.timings.pclk_hz = 24 * 1000 * 1000;
    cfg.timings.h_res   = H_RES;
    cfg.timings.v_res   = V_RES;

    cfg.timings.hsync_pulse_width = 162;
    cfg.timings.hsync_back_porch  = 152;
    cfg.timings.hsync_front_porch = 48;

    cfg.timings.vsync_pulse_width = 45;
    cfg.timings.vsync_back_porch  = 13;
    cfg.timings.vsync_front_porch = 3;

    cfg.timings.flags.pclk_active_neg = 1;

    cfg.data_width = 16;
    cfg.bits_per_pixel = 16;
    cfg.num_fbs = 2;

    cfg.bounce_buffer_size_px = H_RES * 40;

    //cfg.sram_trans_align  = 4;
    //cfg.psram_trans_align = 64;

    cfg.hsync_gpio_num = BoardPins::LCD_HSYNC;
    cfg.vsync_gpio_num = BoardPins::LCD_VSYNC;
    cfg.de_gpio_num    = BoardPins::LCD_DE;
    cfg.pclk_gpio_num  = BoardPins::LCD_PCLK;
    cfg.disp_gpio_num  = BoardPins::LCD_DISP;

    int pins[16] = {
        BoardPins::LCD_DATA0,  BoardPins::LCD_DATA1,
        BoardPins::LCD_DATA2,  BoardPins::LCD_DATA3,
        BoardPins::LCD_DATA4,  BoardPins::LCD_DATA5,
        BoardPins::LCD_DATA6,  BoardPins::LCD_DATA7,
        BoardPins::LCD_DATA8,  BoardPins::LCD_DATA9,
        BoardPins::LCD_DATA10, BoardPins::LCD_DATA11,
        BoardPins::LCD_DATA12, BoardPins::LCD_DATA13,
        BoardPins::LCD_DATA14, BoardPins::LCD_DATA15
    };
    memcpy(cfg.data_gpio_nums, pins, sizeof(pins));

    cfg.flags.fb_in_psram = 1;

    esp_err_t err = esp_lcd_new_rgb_panel(&cfg, &panel_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_lcd_new_rgb_panel failed: %d", err);
        return false;
    }

    err = esp_lcd_panel_init(panel_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "esp_lcd_panel_init failed: %d", err);
        return false;
    }

    // VSYNC Callback
    esp_lcd_rgb_panel_event_callbacks_t cbs = {};
    cbs.on_vsync = &RgbLcdDriver::vsyncCallback;

    err = esp_lcd_rgb_panel_register_event_callbacks(panel_, &cbs, this);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "register_event_callbacks failed: %d", err);
        return false;
    }

    // Framebuffer vom Panel holen
    err = esp_lcd_rgb_panel_get_frame_buffer(panel_, 2,
        reinterpret_cast<void**>(&fb1_),
        reinterpret_cast<void**>(&fb2_));
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "get_frame_buffer failed: %d", err);
        return false;
    }

    front_ = fb1_;
    back_  = fb2_;

    std::memset(front_, 0, H_RES * V_RES * sizeof(color_t));
    std::memset(back_,  0, H_RES * V_RES * sizeof(color_t));

    // Initiales Bild anzeigen
    err = esp_lcd_panel_draw_bitmap(panel_, 0, 0, H_RES, V_RES, front_);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "initial draw_bitmap failed: %d", err);
        return false;
    }

    // WLAN & Power Management
    esp_wifi_set_ps(WIFI_PS_NONE);

    esp_pm_config_t pm_cfg = {};
    pm_cfg.max_freq_mhz       = 240;
    pm_cfg.min_freq_mhz       = 240;
    pm_cfg.light_sleep_enable = false;
    esp_pm_configure(&pm_cfg);

    ESP_LOGI(TAG, "RGB LCD initialized successfully (VSYNC + Double Buffer)");

    return true;
}
*/
/* ================= API ================= */

RgbLcdDriver::color_t* RgbLcdDriver::backBuffer()
{
    return back_;
}

RgbLcdDriver::color_t* RgbLcdDriver::frontBuffer()
{
    return front_;
}

void RgbLcdDriver::swapBuffers()
{
    if (!panel_ || !front_ || !back_) {
        return;
    }

    xSemaphoreTake(drawMutex_, portMAX_DELAY);

    // Auf VSYNC warten
    xSemaphoreTake(vsyncSem_, portMAX_DELAY);

    // Buffer tauschen
    auto* tmp = front_;
    front_ = back_;
    back_  = tmp;

    // Neues Front-Buffer anzeigen
    esp_lcd_panel_draw_bitmap(panel_, 0, 0, H_RES, V_RES, front_);

    xSemaphoreGive(drawMutex_);
}

void RgbLcdDriver::clear(color_t color)
{
    if (!back_) {
        return;
    }

    xSemaphoreTake(drawMutex_, portMAX_DELAY);

    const int pixels = H_RES * V_RES;
    for (int i = 0; i < pixels; ++i) {
        back_[i] = color;
    }

    xSemaphoreGive(drawMutex_);
}

/* ================= BACKLIGHT ================= */

void RgbLcdDriver::backlightOn()
{
    IOExt.writePin(BoardPins::IO_BACKLIGHT, true);
}

void RgbLcdDriver::backlightOff()
{
    IOExt.writePin(BoardPins::IO_BACKLIGHT, false);
}
