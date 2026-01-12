#include "IOExtension.h"
#include "I2CBus.h"
#include "BoardPins.h"
#include "esp_log.h"

static const char* TAG = "IOExt";

#define IO_EXTENSION_ADDR 0x24
#define IO_EXT_REG_MODE   0x02
#define IO_EXT_REG_OUT    0x03
#define IO_EXT_REG_IN     0x04
#define IO_EXT_REG_PWM    0x05
#define IO_EXT_REG_ADC    0x06

IOExtension IOExt;

bool IOExtension::begin()
{
    I2CBusConfig cfg = {
        .sda = BoardPins::I2C_SDA,
        .scl = BoardPins::I2C_SCL,
        .frequency = 400000
    };

    if (!I2C.begin(cfg)) {
        ESP_LOGE(TAG, "I2C init failed");
        return false;
    }

    ESP_LOGI(TAG, "IO-Extension initialized");
    return true;
}

void IOExtension::setMode(uint8_t mask)
{
    I2C.writeByte(IO_EXTENSION_ADDR, IO_EXT_REG_MODE, mask);
}

void IOExtension::writePin(uint8_t pin, bool value)
{
    if (value)
        lastOut |= (1 << pin);
    else
        lastOut &= ~(1 << pin);

    I2C.writeByte(IO_EXTENSION_ADDR, IO_EXT_REG_OUT, lastOut);
}

bool IOExtension::readPin(uint8_t pin)
{
    uint8_t val = 0;
    I2C.readReg(IO_EXTENSION_ADDR, IO_EXT_REG_IN, &val, 1);
    return val & (1 << pin);
}

void IOExtension::setPWM(uint8_t percent)
{
    I2C.writeByte(IO_EXTENSION_ADDR, IO_EXT_REG_PWM, percent);
}

uint16_t IOExtension::readADC()
{
    uint8_t buf[2] = {};
    I2C.readReg(IO_EXTENSION_ADDR, IO_EXT_REG_ADC, buf, 2);
    return (buf[0] << 8) | buf[1];
}
