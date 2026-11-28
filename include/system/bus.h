#pragma once

#include <cstdint>
#include <array>
#include <memory>

#include <system/cpu6502.h>
#include <system/ppu2C02.h>
#include <system/apu2A03.h>
#include <system/cartridge.h>

class Bus
{
public:
    Bus();
    ~Bus();

// Hardware devices
public:
    cpu6502 cpu;
    ppu2C02 ppu;
    apu2A03 apu;
    std::array<uint8_t, 2048> cpuRam;
    std::shared_ptr<Cartridge> cart;

// Reading and writing to system bus
public:
    void write(uint16_t address, uint8_t data);
    uint8_t read(uint16_t address, bool readOnly = false);

    void insertCartridge(const std::shared_ptr<Cartridge>& cartridge);
    void reset();
    void clock();

    // DMA transfer registers for OAM sprite copying ($4014)
    uint8_t dma_page = 0x00;
    uint8_t dma_addr = 0x00;
    uint8_t dma_data = 0x00;
    bool dma_transfer = false;
    bool dma_dummy = true;

    // Controller inputs (0: Player 1, 1: Player 2)
    uint8_t controller[2] = { 0x00, 0x00 };
    uint8_t controller_state[2] = { 0x00, 0x00 };

    uint32_t nSystemClockCounter = 0;
};