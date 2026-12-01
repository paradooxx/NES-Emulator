#include <graphics/nesdisplay.h>

std::string NESdisplay::hex(uint32_t n, uint8_t d)
{
    std::string s(d, '0');
    for (int i = d - 1; i >= 0; i--, n >>= 4)
    {
        s[i] = "0123456789ABCDEF"[n & 0xF];
    }
    return s;
}

void NESdisplay::draw_screen(int x, int y, ppu2C02& ppu, int scale)
{
    if (!draw) return;

    // Outer frame border
    draw->drawRect(x - 2, y - 2, 256 * scale + 4, 240 * scale + 4, Color::WHITE, false);

    // Blit the 256x240 screen texture
    draw->drawBuffer(x, y, 256, 240, ppu.getScreen(), scale);
}

void NESdisplay::draw_pattern_tables(int x, int y, ppu2C02& ppu, uint8_t palette, int scale)
{
    if (!draw) return;

    // Pattern Table 0 ($0000 - $0FFF)
    draw->drawText("Pattern Table 0", x, y - 16, Color::WHITE);
    draw->drawRect(x - 1, y - 1, 128 * scale + 2, 128 * scale + 2, Color::WHITE, false);
    draw->drawBuffer(x, y, 128, 128, ppu.getPatternTable(0, palette), scale);

    // Pattern Table 1 ($1000 - $1FFF)
    int x2 = x + 128 * scale + 16;
    draw->drawText("Pattern Table 1", x2, y - 16, Color::WHITE);
    draw->drawRect(x2 - 1, y - 1, 128 * scale + 2, 128 * scale + 2, Color::WHITE, false);
    draw->drawBuffer(x2, y, 128, 128, ppu.getPatternTable(1, palette), scale);
}

void NESdisplay::draw_palettes(int x, int y, ppu2C02& ppu, uint8_t selectedPalette)
{
    if (!draw) return;

    draw->drawText("Palettes [0-7]", x, y - 16, Color::WHITE);

    // 8 Palettes (0..3 background, 4..7 sprite)
    for (int p = 0; p < 8; p++)
    {
        int row_y = y + (p * 14);

        // Highlight active preview palette
        if (p == selectedPalette)
        {
            draw->drawRect(x - 2, row_y - 1, 62, 13, Color::YELLOW, false);
        }

        for (int c = 0; c < 4; c++)
        {
            Color col = ppu.getColorFromPalette(p, c);
            draw->drawRect(x + (c * 15), row_y, 13, 11, col, true);
        }
    }
}

void NESdisplay::draw_cpu(int x, int y, cpu6502& cpu)
{
    if (!draw) return;

    draw->drawText("STATUS:", x, y, Color::WHITE);

    const char* flagNames = "CZIDBUVN";
    for (int i = 0; i < 8; i++)
    {
        bool isSet = (cpu.status & (1 << i)) != 0;
        char flagChar[2] = { flagNames[i], '\0' };
        draw->drawText(flagChar, x + 65 + (i * 12), y, isSet ? Color::GREEN : Color::RED);
    }

    std::string sPC = "PC: $" + hex(cpu.PC, 4);
    std::string sA  = "A:  $" + hex(cpu.A, 2);
    std::string sX  = "X:  $" + hex(cpu.X, 2);
    std::string sY  = "Y:  $" + hex(cpu.Y, 2);
    std::string sSP = "SP: $" + hex(cpu.SP, 2);

    draw->drawText(sPC.c_str(), x, y + 16, Color::WHITE);
    draw->drawText(sA.c_str(),  x, y + 32, Color::WHITE);
    draw->drawText(sX.c_str(),  x + 70, y + 32, Color::WHITE);
    draw->drawText(sY.c_str(),  x + 140, y + 32, Color::WHITE);
    draw->drawText(sSP.c_str(), x + 210, y + 32, Color::WHITE);
}

void NESdisplay::draw_ram(int x, int y, Bus& bus, uint16_t nAddr, int nRows, int nColumns)
{
    if (!draw) return;

    for (int row = 0; row < nRows; row++)
    {
        std::string offset = "$" + hex(nAddr, 4) + ":";
        for (int col = 0; col < nColumns; col++)
        {
            offset += " " + hex(bus.read(nAddr, true), 2);
            nAddr++;
        }
        draw->drawText(offset.c_str(), x, y + (row * 14), Color::WHITE);
    }
}

void NESdisplay::draw_code(int x, int y, cpu6502& cpu, int nLines)
{
    if (!draw) return;

    auto mapLines = cpu.disassemble(cpu.PC, cpu.PC + 24);
    int line = 0;
    for (auto& entry : mapLines)
    {
        if (line >= nLines) break;
        Color c = (entry.first == cpu.PC) ? Color::GREEN : Color::WHITE;
        draw->drawText(entry.second.c_str(), x, y + (line * 14), c);
        line++;
    }
}

void NESdisplay::draw_instructions(int x, int y, bool isPaused, uint8_t selectedPalette)
{
    if (!draw) return;

    std::string statusText = isPaused ? "[PAUSED]" : "[RUNNING]";
    Color statusColor = isPaused ? Color::YELLOW : Color::GREEN;
    draw->drawText(statusText.c_str(), x, y, statusColor);

    std::string controls = "D-Pad: Arrows/WASD | A: X | B: Z | Start: Enter | Select: Shift | TAB: View | O: Open ROM";
    draw->drawText(controls.c_str(), x + 75, y, Color::WHITE);
}
