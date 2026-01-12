#include "I2CBus.h"
#include "esp_log.h"
#include <inttypes.h>

static const char* TAG = "I2CBus";

I2CBus I2C;

bool I2CBus::begin(const I2CBusConfig& cfg)
{
    mutex = xSemaphoreCreateMutex();
    if (!mutex) {
        ESP_LOGE(TAG, "Failed to create mutex");
        return false;
    }

    i2c_config_t conf = {};
    conf.mode = I2C_MODE_MASTER;
    conf.sda_io_num = cfg.sda;
    conf.scl_io_num = cfg.scl;
    conf.sda_pullup_en = GPIO_PULLUP_ENABLE;
    conf.scl_pullup_en = GPIO_PULLUP_ENABLE;
    conf.master.clk_speed = cfg.frequency;

    esp_err_t err = i2c_param_config(I2C_NUM_0, &conf);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_param_config failed: %d", err);
        return false;
    }

    err = i2c_driver_install(I2C_NUM_0, I2C_MODE_MASTER, 0, 0, 0);
    if (err != ESP_OK) {
        ESP_LOGE(TAG, "i2c_driver_install failed: %d", err);
        return false;
    }

    initialized = true;
    ESP_LOGI(TAG, "I2C initialized (SDA=%d, SCL=%d, %" PRIu32 " Hz)",
         cfg.sda, cfg.scl, cfg.frequency);

    return true;
}

bool I2CBus::write(uint8_t addr, const uint8_t* data, size_t len)
{
    if (!initialized) return false;
    if (!take()) return false;

    esp_err_t err = i2c_master_write_to_device(I2C_NUM_0, addr, data, len, 100 / portTICK_PERIOD_MS);

    give();
    return err == ESP_OK;
}

bool I2CBus::writeByte(uint8_t addr, uint8_t reg, uint8_t value)
{
    uint8_t buf[2] = { reg, value };
    return write(addr, buf, 2);
}

bool I2CBus::read(uint8_t addr, uint8_t* data, size_t len)
{
    if (!initialized) return false;
    if (!take()) return false;

    esp_err_t err = i2c_master_read_from_device(I2C_NUM_0, addr, data, len, 100 / portTICK_PERIOD_MS);

    give();
    return err == ESP_OK;
}

bool I2CBus::readReg(uint8_t addr, uint8_t reg, uint8_t* data, size_t len)
{
    if (!initialized) return false;
    if (!take()) return false;

    esp_err_t err = i2c_master_write_read_device(
        I2C_NUM_0, addr, &reg, 1, data, len, 100 / portTICK_PERIOD_MS
    );

    give();
    return err == ESP_OK;
}
