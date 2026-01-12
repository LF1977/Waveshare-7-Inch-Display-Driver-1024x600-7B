#pragma once
#include "driver/i2c.h"
#include "freertos/semphr.h"

struct I2CBusConfig {
    int sda;
    int scl;
    uint32_t frequency;
};

class I2CBus {
public:
    bool begin(const I2CBusConfig& cfg);

    bool write(uint8_t addr, const uint8_t* data, size_t len);
    bool writeByte(uint8_t addr, uint8_t reg, uint8_t value);
    bool read(uint8_t addr, uint8_t* data, size_t len);
    bool readReg(uint8_t addr, uint8_t reg, uint8_t* data, size_t len);

private:
    SemaphoreHandle_t mutex = nullptr;
    bool initialized = false;

    bool take()   { return xSemaphoreTake(mutex, portMAX_DELAY) == pdTRUE; }
    void give()   { xSemaphoreGive(mutex); }
};

extern I2CBus I2C;
