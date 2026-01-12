#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_log.h"
#include "esp_heap_caps.h"
#include "esp_psram.h"
#include "esp_system.h"

#include "RgbLcdDriver.h"
#include "BoardPins.h"
#include "IOExtension.h"
#include "wlan.h"


static const char* TAG = "MAIN";

extern "C" void app_main()
{
    ESP_LOGI(TAG, "===== SYSTEM START =====");

    // --- PSRAM CHECK ---
    ESP_LOGI(TAG, "Checking PSRAM...");
    if (esp_psram_is_initialized()) {
        ESP_LOGI(TAG, "PSRAM initialized successfully");
    } else {
        ESP_LOGE(TAG, "PSRAM NOT initialized!");
    }

    size_t psram_total = esp_psram_get_size();
    ESP_LOGI(TAG, "PSRAM total size: %u bytes (%.2f MB)",
             psram_total, psram_total / 1024.0 / 1024.0);

    // Heap info
    ESP_LOGI(TAG, "Internal heap free: %u bytes",
             heap_caps_get_free_size(MALLOC_CAP_INTERNAL));

    ESP_LOGI(TAG, "PSRAM heap free: %u bytes",
             heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    wifi_init();
    wifi_connect();


    // --- IO EXTENDER INIT ---
    ESP_LOGI(TAG, "Initializing IO-Expander...");
    IOExt.begin();
    ESP_LOGI(TAG, "IO-Expander ready");

    // ⭐ BACKLIGHT-PIN ALS OUTPUT SETZEN ⭐
    uint8_t modeMask = 0xFF;  // alle Pins INPUT
    modeMask &= ~(1 << BoardPins::IO_BACKLIGHT);  // Backlight-Pin OUTPUT
    IOExt.setMode(modeMask);

    // ⭐ BACKLIGHT EINSCHALTEN ⭐
    IOExt.writePin(BoardPins::IO_BACKLIGHT, true);
    ESP_LOGI(TAG, "Backlight forced ON");
    vTaskDelay(pdMS_TO_TICKS(200));



    // --- LCD DRIVER INIT ---
    RgbLcdDriver lcd;

    ESP_LOGI(TAG, "Initializing LCD driver...");
    if (!lcd.init()) {
        ESP_LOGE(TAG, "LCD driver initialization FAILED!");
        return;
    }
    ESP_LOGI(TAG, "LCD driver initialized successfully");

    // --- FRAMEBUFFER INFO ---
    ESP_LOGI(TAG, "Framebuffer info:");
    ESP_LOGI(TAG, "Front buffer address: %p", lcd.frontBuffer());
    ESP_LOGI(TAG, "Back buffer address:  %p", lcd.backBuffer());
    ESP_LOGI(TAG, "Framebuffer size:     %u bytes",
             RgbLcdDriver::H_RES * RgbLcdDriver::V_RES * sizeof(RgbLcdDriver::color_t));

    // --- BACKLIGHT ON ---
    ESP_LOGI(TAG, "Turning backlight ON...");
    //lcd.backlightOn();

    // --- TEST LOOP ---
    ESP_LOGI(TAG, "Entering test loop...");

    int frame = 0;

    while (true) {
    auto* buf = lcd.backBuffer();

    ESP_LOGI(TAG, "FRAME %d", frame);
    ESP_LOGI(TAG, "Writing to BACK buffer at %p", buf);

    // Fill buffer with a color pattern
    static const uint16_t colors[3] = {0xF800, 0x07E0, 0x001F};
    uint16_t* buf16 = (uint16_t*)buf;

    for (int i = 0; i < RgbLcdDriver::H_RES * RgbLcdDriver::V_RES; i++) {
        buf16[i] = colors[frame % 3];
    }

    ESP_LOGI(TAG, "Requesting buffer swap...");
    lcd.swapBuffers();

        ESP_LOGI(TAG, "Swap complete (VSYNC-synchronized)");

        ESP_LOGI(TAG, "Front buffer is now: %p", lcd.frontBuffer());
        ESP_LOGI(TAG, "Back buffer is now:  %p", lcd.backBuffer());

        frame++;
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
