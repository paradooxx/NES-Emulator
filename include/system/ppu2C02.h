#pragma once

#include <cstdint>
#include <memory>
#include <vector>
#include <graphics/color.h>

class Cartridge;

class ppu2C02
{
public:
    ppu2C02();
    ~ppu2C02();

    // 2C02 communication bus
    uint8_t cpuRead(uint16_t addr, bool readOnly = false);
    void    cpuWrite(uint16_t addr, uint8_t data);

    uint8_t ppuRead(uint16_t addr, bool readOnly = false);
    void    ppuWrite(uint16_t addr, uint8_t data);

    // Cartridge interface
    void connectCartridge(const std::shared_ptr<Cartridge>& cartridge);

    // Clock and state
    void clock();
    void reset();
    bool nmi = false;
    bool frame_complete = false;

    // Direct frame render helper
    void render_frame();

    // Graphic visualization buffers
    const uint32_t* getScreen() const { return sprScreen.data(); }
    const uint32_t* getPatternTable(uint8_t index, uint8_t palette);
    Color getColorFromPalette(uint8_t palette, uint8_t pixel);
    const Color& getSystemColor(uint8_t index) const;

    // Palette read helper (index 0..7, subcolor 0..3)
    uint8_t getPaletteColorIndex(uint8_t palette, uint8_t pixel);

    // Populate pattern tables and nametable with classic demo graphics
    void load_demo_graphics();

public:
    // OAM (Object Attribute Memory) for 64 sprites
    struct sObjectAttributeEntry
    {
        uint8_t y;
        uint8_t id;
        uint8_t attribute;
        uint8_t x;
    };
    sObjectAttributeEntry OAM[64];
    uint8_t oam_addr = 0x00;

    uint8_t* getOAMPtr() { return reinterpret_cast<uint8_t*>(OAM); }

private:
    std::shared_ptr<Cartridge> cart;

    // PPU internal memories
    uint8_t tblName[2][1024];       // 2 nametables (1KB each)
    uint8_t tblPattern[2][4096];    // 2 pattern tables (4KB each, used when CHR-RAM is writable or demo mode)
    uint8_t tblPalette[32];         // 32-byte palette RAM

    // NES system palette (64 standard colors)
    Color palScreen[0x40];

    // Screen pixel buffer (256x240 in 32-bit ARGB)
    std::vector<uint32_t> sprScreen;

    // Pattern table preview pixel buffers (128x128 in 32-bit ARGB)
    std::vector<uint32_t> sprPatternTable[2];

    // Scanline & cycle timing
    int16_t scanline = 0;
    int16_t cycle = 0;

    // PPU status registers
    union
    {
        struct
        {
            uint8_t unused : 5;
            uint8_t sprite_overflow : 1;
            uint8_t sprite_zero_hit : 1;
            uint8_t vertical_blank : 1;
        };
        uint8_t reg;
    } status;

    union
    {
        struct
        {
            uint8_t grayscale : 1;
            uint8_t render_background_left : 1;
            uint8_t render_sprites_left : 1;
            uint8_t render_background : 1;
            uint8_t render_sprites : 1;
            uint8_t enhance_red : 1;
            uint8_t enhance_green : 1;
            uint8_t enhance_blue : 1;
        };
        uint8_t reg;
    } mask;

    union
    {
        struct
        {
            uint8_t nametable_x : 1;
            uint8_t nametable_y : 1;
            uint8_t increment_mode : 1;
            uint8_t pattern_sprite : 1;
            uint8_t pattern_background : 1;
            uint8_t sprite_size : 1;
            uint8_t slave_mode : 1;
            uint8_t enable_nmi : 1;
        };
        uint8_t reg;
    } control;

    // Loopy VRAM address registers
    union loopy_register
    {
        struct
        {
            uint16_t coarse_x : 5;
            uint16_t coarse_y : 5;
            uint16_t nametable_x : 1;
            uint16_t nametable_y : 1;
            uint16_t fine_y : 3;
            uint16_t unused : 1;
        };
        uint16_t reg = 0x0000;
    };

    loopy_register vram_addr;
    loopy_register tram_addr;

    uint8_t fine_x = 0x00;
    uint8_t address_latch = 0x00;
    uint8_t ppu_data_buffer = 0x00;

    // Background rendering internal shift registers
    uint8_t  bg_next_tile_id     = 0x00;
    uint8_t  bg_next_tile_attrib = 0x00;
    uint8_t  bg_next_tile_lsb    = 0x00;
    uint8_t  bg_next_tile_msb    = 0x00;
    uint16_t bg_shifter_pattern_lo = 0x0000;
    uint16_t bg_shifter_pattern_hi = 0x0000;
    uint16_t bg_shifter_attrib_lo  = 0x0000;
    uint16_t bg_shifter_attrib_hi  = 0x0000;
};
