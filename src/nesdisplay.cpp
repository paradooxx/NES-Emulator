#include <graphics/nesdisplay.h>

std::string hex(uint32_t n, uint8_t d)
{
    std::string s(d, '0');
    for(int i = d - 1 ; i >= 0 ; i--, n >>= 4)
    {
        s[i] = "0123456789ABCDEF"[n & 0xF];
    }
    return s;
}

void NESdisplay::draw_ram(int x, int y, uint16_t nAddr, int nRows, int nColumns)
{
    int nRamX = x;
    int nRamY = y;
    for(int row = 0 ; row < nRows ; row++)
    {
        std::string offset = "$" + hex(nAddr, 4) + ":";
    }
}

void NESdisplay::draw_cpu(int x, int y)
{

}

void NESdisplay::draw_code(int x, int y, int nLines)
{

}