#pragma once
#include <cstdint>

class IOExtension {
public:
    bool begin();

    void setMode(uint8_t mask);
    void writePin(uint8_t pin, bool value);
    bool readPin(uint8_t pin);

    void setPWM(uint8_t percent);
    uint16_t readADC();

private:
    uint8_t lastOut = 0xFF;
};

extern IOExtension IOExt;
