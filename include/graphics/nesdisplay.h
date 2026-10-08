#pragma once

#include <iostream>
#include <sstream>

#include <graphics/draw.h>
#include <system/bus.h>
#include <system/cpu6502.h>

class NESdisplay
{
public:
    void draw_ram(int x, int y, uint16_t nAddr, int nRows, int nColumns);
    void draw_cpu(int x, int y);
    void draw_code(int x, int y, int nLines);
};
