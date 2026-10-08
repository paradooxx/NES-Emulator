#pragma once

#include <cstdint>
#include <string>
#include <sstream>
#include <graphics/draw.h>
#include <system/bus.h>
#include <system/cpu6502.h>
#include <system/ppu2C02.h>

class NESdisplay
{
public:
    NESdisplay(Draw* drawInstance) : draw(drawInstance) {}
    ~NESdisplay() = default;

    // NES Graphic components
    void draw_screen(int x, int y, ppu2C02& ppu, int scale = 2);
    void draw_pattern_tables(int x, int y, ppu2C02& ppu, uint8_t palette = 0, int scale = 1);
    void draw_palettes(int x, int y, ppu2C02& ppu, uint8_t selectedPalette = 0);

    // Debugging overlays
    void draw_cpu(int x, int y, cpu6502& cpu);
    void draw_ram(int x, int y, Bus& bus, uint16_t nAddr, int nRows, int nColumns);
    void draw_code(int x, int y, cpu6502& cpu, int nLines);
    void draw_instructions(int x, int y, bool isPaused, uint8_t selectedPalette);

private:
    Draw* draw;
    std::string hex(uint32_t n, uint8_t d);
};
