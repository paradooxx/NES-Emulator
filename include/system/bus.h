#pragma once

#include <cstdint>
#include <array>

#include <system/cpu6502.h>

class Bus
{
public:
    Bus();
    ~Bus();

// devices
public:
    cpu6502 cpu;
    std::array<uint8_t, 64 * 1024> ram;

// reading and writing
public:
    void write(uint16_t address, uint8_t data);
    uint8_t read(uint16_t address, bool readOnly = false);
};