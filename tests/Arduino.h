#pragma once

#include <cstdint>

constexpr uint8_t LOW = 0;
constexpr uint8_t HIGH = 1;
constexpr uint8_t INPUT = 0;
constexpr uint8_t OUTPUT = 1;

void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t level);
void delayMicroseconds(unsigned int us);
void delay(unsigned long ms);
unsigned long millis();
unsigned long pulseIn(uint8_t pin, uint8_t level, unsigned long timeout = 1000000UL);

class TestSerial {
public:
    void begin(unsigned long baud);
    int available();
    int availableForWrite();
    int read();
    void println(char byte);
};

extern TestSerial Serial;
