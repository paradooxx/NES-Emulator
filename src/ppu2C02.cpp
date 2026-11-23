#include <system/ppu2C02.h>
#include <system/cartridge.h>
#include <cstring>
#include <algorithm>

ppu2C02::ppu2C02()
{
    // Standard authentic 2C02 NES RGB palette (64 colors)
    palScreen[0x00] = Color(84, 84, 84);
    palScreen[0x01] = Color(0, 30, 116);
    palScreen[0x02] = Color(8, 16, 144);
    palScreen[0x03] = Color(48, 0, 136);
    palScreen[0x04] = Color(68, 0, 100);
    palScreen[0x05] = Color(92, 0, 48);
    palScreen[0x06] = Color(84, 4, 0);
    palScreen[0x07] = Color(60, 24, 0);
    palScreen[0x08] = Color(32, 42, 0);
    palScreen[0x09] = Color(8, 58, 0);
    palScreen[0x0A] = Color(0, 64, 0);
    palScreen[0x0B] = Color(0, 60, 0);
    palScreen[0x0C] = Color(0, 50, 60);
    palScreen[0x0D] = Color(0, 0, 0);
    palScreen[0x0E] = Color(0, 0, 0);
    palScreen[0x0F] = Color(0, 0, 0);

    palScreen[0x10] = Color(152, 150, 152);
    palScreen[0x11] = Color(8, 76, 196);
    palScreen[0x12] = Color(48, 50, 236);
    palScreen[0x13] = Color(92, 30, 228);
    palScreen[0x14] = Color(136, 20, 176);
    palScreen[0x15] = Color(160, 20, 100);
    palScreen[0x16] = Color(152, 34, 32);
    palScreen[0x17] = Color(120, 60, 0);
    palScreen[0x18] = Color(84, 90, 0);
    palScreen[0x19] = Color(40, 114, 0);
    palScreen[0x1A] = Color(8, 124, 0);
    palScreen[0x1B] = Color(0, 118, 40);
    palScreen[0x1C] = Color(0, 102, 120);
    palScreen[0x1D] = Color(0, 0, 0);
    palScreen[0x1E] = Color(0, 0, 0);
    palScreen[0x1F] = Color(0, 0, 0);

    palScreen[0x20] = Color(236, 238, 236);
    palScreen[0x21] = Color(76, 154, 236);
    palScreen[0x22] = Color(120, 124, 236);
    palScreen[0x23] = Color(176, 98, 236);
    palScreen[0x24] = Color(228, 84, 236);
    palScreen[0x25] = Color(236, 88, 180);
    palScreen[0x26] = Color(236, 106, 100);
    palScreen[0x27] = Color(212, 136, 32);
    palScreen[0x28] = Color(160, 170, 0);
    palScreen[0x29] = Color(116, 196, 0);
    palScreen[0x2A] = Color(76, 208, 32);
    palScreen[0x2B] = Color(56, 204, 108);
    palScreen[0x2C] = Color(56, 180, 204);
    palScreen[0x2D] = Color(60, 60, 60);
    palScreen[0x2E] = Color(0, 0, 0);
    palScreen[0x2F] = Color(0, 0, 0);

    palScreen[0x30] = Color(236, 238, 236);
    palScreen[0x31] = Color(168, 204, 236);
    palScreen[0x32] = Color(188, 188, 236);
    palScreen[0x33] = Color(212, 178, 236);
    palScreen[0x34] = Color(236, 174, 236);
    palScreen[0x35] = Color(236, 174, 212);
    palScreen[0x36] = Color(236, 180, 176);
    palScreen[0x37] = Color(228, 196, 144);
    palScreen[0x38] = Color(204, 210, 120);
    palScreen[0x39] = Color(180, 222, 120);
    palScreen[0x3A] = Color(168, 226, 144);
    palScreen[0x3B] = Color(152, 226, 180);
    palScreen[0x3C] = Color(160, 214, 228);
    palScreen[0x3D] = Color(160, 162, 160);
    palScreen[0x3E] = Color(0, 0, 0);
    palScreen[0x3F] = Color(0, 0, 0);

    sprScreen.resize(256 * 240, 0xFF000000);
    sprPatternTable[0].resize(128 * 128, 0xFF000000);
    sprPatternTable[1].resize(128 * 128, 0xFF000000);

    reset();
    load_demo_graphics();
}

ppu2C02::~ppu2C02()
{
}

void ppu2C02::connectCartridge(const std::shared_ptr<Cartridge>& cartridge)
{
    cart = cartridge;
}

void ppu2C02::reset()
{
    fine_x = 0x00;
    address_latch = 0x00;
    ppu_data_buffer = 0x00;
    scanline = 0;
    cycle = 0;
    status.reg = 0x00;
    mask.reg = 0x00;
    control.reg = 0x00;
    vram_addr.reg = 0x0000;
    tram_addr.reg = 0x0000;
    nmi = false;
    frame_complete = false;

    std::memset(tblName, 0, sizeof(tblName));
    std::memset(tblPalette, 0, sizeof(tblPalette));
    std::memset(OAM, 0, sizeof(OAM));
}

const Color& ppu2C02::getSystemColor(uint8_t index) const
{
    return palScreen[index & 0x3F];
}

uint8_t ppu2C02::getPaletteColorIndex(uint8_t palette, uint8_t pixel)
{
    return ppuRead(0x3F00 + (palette << 2) + pixel) & 0x3F;
}

Color ppu2C02::getColorFromPalette(uint8_t palette, uint8_t pixel)
{
    return getSystemColor(getPaletteColorIndex(palette, pixel));
}

// CPU bus reading ($2000 - $2007)
uint8_t ppu2C02::cpuRead(uint16_t addr, bool readOnly)
{
    uint8_t data = 0x00;
    switch (addr & 0x0007)
    {
    case 0x0000: // Control
        break;
    case 0x0001: // Mask
        break;
    case 0x0002: // Status
        data = (status.reg & 0xE0) | (ppu_data_buffer & 0x1F);
        if (!readOnly)
        {
            status.vertical_blank = 0;
            address_latch = 0;
        }
        break;
    case 0x0003: // OAM Address
        break;
    case 0x0004: // OAM Data
        data = reinterpret_cast<uint8_t*>(OAM)[oam_addr];
        break;
    case 0x0005: // Scroll
        break;
    case 0x0006: // PPU Address
        break;
    case 0x0007: // PPU Data
        data = ppu_data_buffer;
        ppu_data_buffer = ppuRead(vram_addr.reg);
        if (vram_addr.reg >= 0x3F00)
        {
            data = ppu_data_buffer;
        }
        if (!readOnly)
        {
            vram_addr.reg += (control.increment_mode ? 32 : 1);
        }
        break;
    }
    return data;
}

// CPU bus writing ($2000 - $2007)
void ppu2C02::cpuWrite(uint16_t addr, uint8_t data)
{
    switch (addr & 0x0007)
    {
    case 0x0000: // Control
        control.reg = data;
        tram_addr.nametable_x = control.nametable_x;
        tram_addr.nametable_y = control.nametable_y;
        break;
    case 0x0001: // Mask
        mask.reg = data;
        break;
    case 0x0002: // Status
        break;
    case 0x0003: // OAM Address
        oam_addr = data;
        break;
    case 0x0004: // OAM Data
        reinterpret_cast<uint8_t*>(OAM)[oam_addr] = data;
        break;
    case 0x0005: // Scroll
        if (address_latch == 0)
        {
            fine_x = data & 0x07;
            tram_addr.coarse_x = data >> 3;
            address_latch = 1;
        }
        else
        {
            tram_addr.fine_y = data & 0x07;
            tram_addr.coarse_y = data >> 3;
            address_latch = 0;
        }
        break;
    case 0x0006: // PPU Address
        if (address_latch == 0)
        {
            tram_addr.reg = (uint16_t)((data & 0x3F) << 8) | (tram_addr.reg & 0x00FF);
            address_latch = 1;
        }
        else
        {
            tram_addr.reg = (tram_addr.reg & 0xFF00) | data;
            vram_addr = tram_addr;
            address_latch = 0;
        }
        break;
    case 0x0007: // PPU Data
        ppuWrite(vram_addr.reg, data);
        vram_addr.reg += (control.increment_mode ? 32 : 1);
        break;
    }
}

// PPU bus read
uint8_t ppu2C02::ppuRead(uint16_t addr, bool readOnly)
{
    uint8_t data = 0x00;
    addr &= 0x3FFF;

    if (cart && cart->ppuRead(addr, data))
    {
        // Read directly from cartridge CHR-ROM/RAM
    }
    else if (addr <= 0x1FFF)
    {
        // Read from internal pattern table (demo mode or CHR-RAM)
        data = tblPattern[(addr & 0x1000) >> 12][addr & 0x0FFF];
    }
    else if (addr >= 0x2000 && addr <= 0x3EFF)
    {
        addr &= 0x0FFF;
        // Handle nametable mirroring
        if (cart && cart->mirror == Cartridge::VERTICAL)
        {
            if (addr <= 0x03FF)       data = tblName[0][addr & 0x03FF];
            else if (addr <= 0x07FF)  data = tblName[0][addr & 0x03FF];
            else if (addr <= 0x0BFF)  data = tblName[0][addr & 0x03FF];
            else                      data = tblName[1][addr & 0x03FF];
        }
        else // Horizontal mirroring (default)
        {
            if (addr <= 0x03FF)       data = tblName[0][addr & 0x03FF];
            else if (addr <= 0x07FF)  data = tblName[0][addr & 0x03FF];
            else if (addr <= 0x0BFF)  data = tblName[1][addr & 0x03FF];
            else                      data = tblName[1][addr & 0x03FF];
        }
    }
    else if (addr >= 0x3F00 && addr <= 0x3FFF)
    {
        addr &= 0x001F;
        // Palette mirrors
        if (addr == 0x0010) addr = 0x0000;
        if (addr == 0x0014) addr = 0x0004;
        if (addr == 0x0018) addr = 0x0008;
        if (addr == 0x001C) addr = 0x000C;

        data = tblPalette[addr] & (mask.grayscale ? 0x30 : 0x3F);
    }

    return data;
}

// PPU bus write
void ppu2C02::ppuWrite(uint16_t addr, uint8_t data)
{
    addr &= 0x3FFF;

    if (cart && cart->ppuWrite(addr, data))
    {
        // Written to Cartridge CHR-RAM
    }
    else if (addr <= 0x1FFF)
    {
        tblPattern[(addr & 0x1000) >> 12][addr & 0x0FFF] = data;
    }
    else if (addr >= 0x2000 && addr <= 0x3EFF)
    {
        addr &= 0x0FFF;
        if (cart && cart->mirror == Cartridge::VERTICAL)
        {
            if (addr <= 0x03FF)       tblName[0][addr & 0x03FF] = data;
            else if (addr <= 0x07FF)  tblName[1][addr & 0x03FF] = data;
            else if (addr <= 0x0BFF)  tblName[0][addr & 0x03FF] = data;
            else                      tblName[1][addr & 0x03FF] = data;
        }
        else // Horizontal mirroring
        {
            if (addr <= 0x03FF)       tblName[0][addr & 0x03FF] = data;
            else if (addr <= 0x07FF)  tblName[0][addr & 0x03FF] = data;
            else if (addr <= 0x0BFF)  tblName[1][addr & 0x03FF] = data;
            else                      tblName[1][addr & 0x03FF] = data;
        }
    }
    else if (addr >= 0x3F00 && addr <= 0x3FFF)
    {
        addr &= 0x001F;
        if (addr == 0x0010) addr = 0x0000;
        if (addr == 0x0014) addr = 0x0004;
        if (addr == 0x0018) addr = 0x0008;
        if (addr == 0x001C) addr = 0x000C;
        tblPalette[addr] = data;
    }
}

// Full frame software renderer for background and sprites
void ppu2C02::render_frame()
{
    // Universal background color from palette $3F00
    uint8_t universal_bg = ppuRead(0x3F00) & 0x3F;
    const Color& bg_c = palScreen[universal_bg];
    uint32_t bg_argb = (0xFF << 24) | (bg_c.getR() << 16) | (bg_c.getG() << 8) | bg_c.getB();

    // Track opaque background pixels for sprite priority checks
    std::vector<bool> bg_opaque(256 * 240, false);

    // 1. Render Background
    if (mask.render_background)
    {
        uint16_t bg_pattern_base = control.pattern_background ? 0x1000 : 0x0000;

        // Effective scroll origin from tram_addr and fine_x
        int base_scroll_x = (tram_addr.nametable_x * 256) + (tram_addr.coarse_x * 8) + fine_x;
        int base_scroll_y = (tram_addr.nametable_y * 240) + (tram_addr.coarse_y * 8) + tram_addr.fine_y;

        for (int sy = 0; sy < 240; sy++)
        {
            int world_y = (base_scroll_y + sy) % 480;
            int nt_y = world_y / 240;
            int tile_px_y = world_y % 240;
            int tile_row = tile_px_y / 8;
            int fine_py = tile_px_y % 8;

            for (int sx = 0; sx < 256; sx++)
            {
                if (sx < 8 && !mask.render_background_left)
                {
                    sprScreen[sy * 256 + sx] = bg_argb;
                    continue;
                }

                int world_x = (base_scroll_x + sx) % 512;
                int nt_x = world_x / 256;
                int tile_px_x = world_x % 256;
                int tile_col = tile_px_x / 8;
                int fine_px = tile_px_x % 8;

                uint16_t nt_base = 0x2000 + (nt_x * 0x0400) + (nt_y * 0x0800);
                uint16_t nt_addr = nt_base + (tile_row * 32) + tile_col;
                uint8_t tile_id = ppuRead(nt_addr);

                uint16_t attr_addr = nt_base + 0x03C0 + ((tile_row / 4) * 8) + (tile_col / 4);
                uint8_t attr_byte = ppuRead(attr_addr);

                int quad_x = (tile_col % 4) / 2;
                int quad_y = (tile_row % 4) / 2;
                int shift = (quad_y * 4) + (quad_x * 2);
                uint8_t pal_idx = (attr_byte >> shift) & 0x03;

                uint16_t tile_pattern_addr = bg_pattern_base + (tile_id << 4);
                uint8_t plane0 = ppuRead(tile_pattern_addr + fine_py);
                uint8_t plane1 = ppuRead(tile_pattern_addr + fine_py + 8);

                uint8_t bit0 = (plane0 >> (7 - fine_px)) & 0x01;
                uint8_t bit1 = (plane1 >> (7 - fine_px)) & 0x01;
                uint8_t pixel_val = (bit1 << 1) | bit0;

                if (pixel_val != 0)
                {
                    bg_opaque[sy * 256 + sx] = true;
                    uint8_t color_nes = ppuRead(0x3F00 + (pal_idx << 2) + pixel_val) & 0x3F;
                    const Color& c = palScreen[color_nes];
                    sprScreen[sy * 256 + sx] = (0xFF << 24) | (c.getR() << 16) | (c.getG() << 8) | c.getB();
                }
                else
                {
                    sprScreen[sy * 256 + sx] = bg_argb;
                }
            }
        }
    }
    else
    {
        std::fill(sprScreen.begin(), sprScreen.end(), bg_argb);
    }

    // 2. Render Sprites (64 sprites from OAM, drawn in reverse order for priority)
    if (mask.render_sprites)
    {
        for (int i = 63; i >= 0; i--)
        {
            uint8_t spr_y = OAM[i].y;
            uint8_t spr_id = OAM[i].id;
            uint8_t spr_attr = OAM[i].attribute;
            uint8_t spr_x = OAM[i].x;

            if (spr_y >= 239) continue;

            uint8_t spr_palette = (spr_attr & 0x03) + 4;
            bool priority_behind = (spr_attr & 0x20) != 0;
            bool flip_h = (spr_attr & 0x40) != 0;
            bool flip_v = (spr_attr & 0x80) != 0;

            int spr_height = control.sprite_size ? 16 : 8;

            for (int py = 0; py < spr_height; py++)
            {
                uint16_t tile_addr;
                int row_offset;

                if (control.sprite_size) // 8x16 Sprite Mode
                {
                    uint16_t spr_table = (spr_id & 0x01) ? 0x1000 : 0x0000;
                    int effective_py = flip_v ? (15 - py) : py;
                    uint8_t tile_index = (effective_py < 8) ? (spr_id & 0xFE) : ((spr_id & 0xFE) + 1);
                    row_offset = effective_py % 8;
                    tile_addr = spr_table + (tile_index << 4);
                }
                else // 8x8 Sprite Mode
                {
                    uint16_t spr_table = control.pattern_sprite ? 0x1000 : 0x0000;
                    int effective_py = flip_v ? (7 - py) : py;
                    row_offset = effective_py;
                    tile_addr = spr_table + (spr_id << 4);
                }

                uint8_t plane0 = ppuRead(tile_addr + row_offset);
                uint8_t plane1 = ppuRead(tile_addr + row_offset + 8);

                for (int px = 0; px < 8; px++)
                {
                    int col = flip_h ? px : (7 - px);
                    uint8_t bit0 = (plane0 >> col) & 0x01;
                    uint8_t bit1 = (plane1 >> col) & 0x01;
                    uint8_t pixel_val = (bit1 << 1) | bit0;

                    if (pixel_val != 0)
                    {
                        int sx = spr_x + px;
                        int sy = spr_y + py + 1; // Sprites are offset by +1 scanline on NES

                        if (sx >= 0 && sx < 256 && sy >= 0 && sy < 240)
                        {
                            if (sx < 8 && !mask.render_sprites_left)
                            {
                                continue;
                            }

                            if (priority_behind && bg_opaque[sy * 256 + sx])
                            {
                                continue;
                            }

                            uint8_t color_nes = ppuRead(0x3F00 + (spr_palette << 2) + pixel_val) & 0x3F;
                            const Color& c = palScreen[color_nes];
                            sprScreen[sy * 256 + sx] = (0xFF << 24) | (c.getR() << 16) | (c.getG() << 8) | c.getB();
                        }
                    }
                }
            }
        }
    }
}

// Clock tick advancing PPU scanline and cycle
void ppu2C02::clock()
{
    cycle++;
    if (cycle >= 341)
    {
        cycle = 0;
        scanline++;
        if (scanline >= 261)
        {
            scanline = -1;
            frame_complete = true;
        }
    }

    // Check Sprite 0 hit condition
    if (mask.render_background && mask.render_sprites && !status.sprite_zero_hit)
    {
        int spr0_height = control.sprite_size ? 16 : 8;
        if (scanline >= (OAM[0].y + 1) && scanline < (OAM[0].y + 1 + spr0_height) &&
            cycle >= OAM[0].x && cycle < (OAM[0].x + 8))
        {
            status.sprite_zero_hit = 1;
        }
    }

    // Set VBlank and trigger NMI
    if (scanline == 241 && cycle == 1)
    {
        status.vertical_blank = 1;
        if (control.enable_nmi)
        {
            nmi = true;
        }
        render_frame();
    }

    // Clear VBlank on pre-render scanline
    if (scanline == -1 && cycle == 1)
    {
        status.vertical_blank = 0;
        status.sprite_zero_hit = 0;
        status.sprite_overflow = 0;
    }
}

// Extract a 128x128 preview image for Pattern Table 0 or 1
const uint32_t* ppu2C02::getPatternTable(uint8_t index, uint8_t palette)
{
    uint16_t base_addr = (index == 0) ? 0x0000 : 0x1000;
    auto& target_buffer = sprPatternTable[index & 1];

    for (int tile_y = 0; tile_y < 16; tile_y++)
    {
        for (int tile_x = 0; tile_x < 16; tile_x++)
        {
            int tile_idx = (tile_y * 16) + tile_x;
            uint16_t offset = base_addr + (tile_idx << 4);

            for (int row = 0; row < 8; row++)
            {
                uint8_t plane0 = ppuRead(offset + row);
                uint8_t plane1 = ppuRead(offset + row + 8);

                for (int col = 0; col < 8; col++)
                {
                    uint8_t bit0 = (plane0 >> (7 - col)) & 0x01;
                    uint8_t bit1 = (plane1 >> (7 - col)) & 0x01;
                    uint8_t pixel_val = (bit1 << 1) | bit0;

                    Color c = getColorFromPalette(palette, pixel_val);
                    uint32_t argb = (0xFF << 24) | (c.getR() << 16) | (c.getG() << 8) | c.getB();

                    int px = (tile_x * 8) + col;
                    int py = (tile_y * 8) + row;
                    target_buffer[py * 128 + px] = argb;
                }
            }
        }
    }

    return target_buffer.data();
}

// Populate authentic NES graphics into pattern tables and nametable
void ppu2C02::load_demo_graphics()
{
    // Helper to store an 8x8 tile (plane0 and plane1)
    auto set_tile = [&](int table, int id, const uint8_t p0[8], const uint8_t p1[8])
    {
        for (int i = 0; i < 8; i++)
        {
            tblPattern[table][id * 16 + i]     = p0[i];
            tblPattern[table][id * 16 + i + 8] = p1[i];
        }
    };

    // 1. Classic 8x8 font characters ('0'-'9', 'A'-'Z', etc.)
    const uint8_t font_digits[10][8] = {
        {0x3C, 0x66, 0x6E, 0x76, 0x66, 0x66, 0x3C, 0x00}, // 0
        {0x18, 0x38, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00}, // 1
        {0x3C, 0x66, 0x06, 0x1C, 0x30, 0x66, 0x7E, 0x00}, // 2
        {0x3C, 0x66, 0x06, 0x1C, 0x06, 0x66, 0x3C, 0x00}, // 3
        {0x0C, 0x1C, 0x34, 0x64, 0x7E, 0x04, 0x0C, 0x00}, // 4
        {0x7E, 0x60, 0x7C, 0x06, 0x06, 0x66, 0x3C, 0x00}, // 5
        {0x1C, 0x30, 0x60, 0x7C, 0x66, 0x66, 0x3C, 0x00}, // 6
        {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x30, 0x30, 0x00}, // 7
        {0x3C, 0x66, 0x66, 0x3C, 0x66, 0x66, 0x3C, 0x00}, // 8
        {0x3C, 0x66, 0x66, 0x3E, 0x06, 0x0C, 0x38, 0x00}  // 9
    };

    const uint8_t font_letters[26][8] = {
        {0x18, 0x3C, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00}, // A
        {0x7C, 0x66, 0x66, 0x7C, 0x66, 0x66, 0x7C, 0x00}, // B
        {0x3C, 0x66, 0x60, 0x60, 0x60, 0x66, 0x3C, 0x00}, // C
        {0x78, 0x6C, 0x66, 0x66, 0x66, 0x6C, 0x78, 0x00}, // D
        {0x7E, 0x60, 0x60, 0x78, 0x60, 0x60, 0x7E, 0x00}, // E
        {0x7E, 0x60, 0x60, 0x78, 0x60, 0x60, 0x60, 0x00}, // F
        {0x3C, 0x66, 0x60, 0x6E, 0x66, 0x66, 0x3C, 0x00}, // G
        {0x66, 0x66, 0x66, 0x7E, 0x66, 0x66, 0x66, 0x00}, // H
        {0x3C, 0x18, 0x18, 0x18, 0x18, 0x18, 0x3C, 0x00}, // I
        {0x0E, 0x06, 0x06, 0x06, 0x66, 0x66, 0x3C, 0x00}, // J
        {0x66, 0x6C, 0x78, 0x70, 0x78, 0x6C, 0x66, 0x00}, // K
        {0x60, 0x60, 0x60, 0x60, 0x60, 0x60, 0x7E, 0x00}, // L
        {0x63, 0x77, 0x7F, 0x6B, 0x63, 0x63, 0x63, 0x00}, // M
        {0x66, 0x76, 0x7E, 0x7E, 0x6E, 0x66, 0x66, 0x00}, // N
        {0x3C, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00}, // O
        {0x7C, 0x66, 0x66, 0x7C, 0x60, 0x60, 0x60, 0x00}, // P
        {0x3C, 0x66, 0x66, 0x66, 0x6E, 0x3C, 0x06, 0x00}, // Q
        {0x7C, 0x66, 0x66, 0x7C, 0x78, 0x6C, 0x66, 0x00}, // R
        {0x3C, 0x66, 0x60, 0x3C, 0x06, 0x66, 0x3C, 0x00}, // S
        {0x7E, 0x18, 0x18, 0x18, 0x18, 0x18, 0x18, 0x00}, // T
        {0x66, 0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x00}, // U
        {0x66, 0x66, 0x66, 0x66, 0x66, 0x3C, 0x18, 0x00}, // V
        {0x63, 0x63, 0x63, 0x6B, 0x7F, 0x77, 0x63, 0x00}, // W
        {0x66, 0x66, 0x3C, 0x18, 0x3C, 0x66, 0x66, 0x00}, // X
        {0x66, 0x66, 0x66, 0x3C, 0x18, 0x18, 0x18, 0x00}, // Y
        {0x7E, 0x06, 0x0C, 0x18, 0x30, 0x60, 0x7E, 0x00}  // Z
    };

    uint8_t zeros[8] = {0};

    // Store fonts into Pattern Table 0 (ID 0x20..0x5A matching ASCII)
    for (int i = 0; i < 10; i++)
    {
        set_tile(0, '0' + i, font_digits[i], zeros);
        set_tile(1, '0' + i, font_digits[i], zeros);
    }
    for (int i = 0; i < 26; i++)
    {
        set_tile(0, 'A' + i, font_letters[i], zeros);
        set_tile(1, 'A' + i, font_letters[i], zeros);
    }

    // Special symbols: Space, hyphen, coin icon '$', copyright '(C)'
    uint8_t hyphen[8] = {0x00, 0x00, 0x00, 0x7E, 0x7E, 0x00, 0x00, 0x00};
    uint8_t colon[8]  = {0x00, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00, 0x00};
    uint8_t exclam[8] = {0x18, 0x18, 0x18, 0x18, 0x00, 0x18, 0x18, 0x00};
    set_tile(0, '-', hyphen, zeros);
    set_tile(0, ':', colon, zeros);
    set_tile(0, '!', exclam, zeros);

    // 2. Classic Level Environment Tiles:
    // Tile 0x80: Ground Block (brown cracked brick)
    uint8_t ground_p0[8] = {0xFF, 0x80, 0x8F, 0x88, 0xFF, 0x08, 0xF8, 0x88};
    uint8_t ground_p1[8] = {0xFF, 0xFF, 0xF0, 0xF0, 0xFF, 0xF0, 0x0F, 0x77};
    set_tile(0, 0x80, ground_p0, ground_p1);

    // Tile 0x81: Brick Block
    uint8_t brick_p0[8] = {0xFF, 0xBD, 0xBD, 0xFF, 0xDB, 0xDB, 0xFF, 0x00};
    uint8_t brick_p1[8] = {0x00, 0x42, 0x42, 0x00, 0x24, 0x24, 0x00, 0xFF};
    set_tile(0, 0x81, brick_p0, brick_p1);

    // Tile 0x82: Question Block '?'
    uint8_t qblock_p0[8] = {0x7E, 0xBD, 0x99, 0xDB, 0xDB, 0xDB, 0xBD, 0x7E};
    uint8_t qblock_p1[8] = {0xFF, 0x81, 0xA5, 0x99, 0xE7, 0xBD, 0x81, 0xFF};
    set_tile(0, 0x82, qblock_p0, qblock_p1);

    // Tile 0x83: Hard Block / Stone
    uint8_t stone_p0[8] = {0xFE, 0x82, 0xBA, 0xAA, 0xAA, 0xAA, 0x82, 0xFE};
    uint8_t stone_p1[8] = {0x00, 0x7E, 0x46, 0x56, 0x56, 0x56, 0x7E, 0x00};
    set_tile(0, 0x83, stone_p0, stone_p1);

    // Warp Pipe Tiles (0x84: top-left, 0x85: top-right, 0x86: shaft-left, 0x87: shaft-right)
    uint8_t pipe_tl_p0[8] = {0xFF, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0xFF};
    uint8_t pipe_tl_p1[8] = {0xFF, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0xFF};
    uint8_t pipe_tr_p0[8] = {0xFF, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0xFF};
    uint8_t pipe_tr_p1[8] = {0xFF, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFE, 0xFF};
    uint8_t pipe_sl_p0[8] = {0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0, 0xC0};
    uint8_t pipe_sl_p1[8] = {0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F, 0x3F};
    uint8_t pipe_sr_p0[8] = {0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03, 0x03};
    uint8_t pipe_sr_p1[8] = {0xFC, 0xFC, 0xFC, 0xFC, 0xFC, 0xFC, 0xFC, 0xFC};
    set_tile(0, 0x84, pipe_tl_p0, pipe_tl_p1);
    set_tile(0, 0x85, pipe_tr_p0, pipe_tr_p1);
    set_tile(0, 0x86, pipe_sl_p0, pipe_sl_p1);
    set_tile(0, 0x87, pipe_sr_p0, pipe_sr_p1);

    // Cloud Tiles (0x88: top-left, 0x89: top-mid, 0x8A: top-right, 0x8B: bot-left, 0x8C: bot-mid, 0x8D: bot-right)
    uint8_t cloud_tl_p0[8] = {0x00, 0x07, 0x1F, 0x3F, 0x7F, 0x7F, 0xFF, 0xFF};
    uint8_t cloud_tm_p0[8] = {0x3C, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t cloud_tr_p0[8] = {0x00, 0xE0, 0xF8, 0xFC, 0xFE, 0xFE, 0xFF, 0xFF};
    uint8_t cloud_bl_p0[8] = {0xFF, 0x7F, 0x7F, 0x3F, 0x1F, 0x07, 0x00, 0x00};
    uint8_t cloud_bm_p0[8] = {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00};
    uint8_t cloud_br_p0[8] = {0xFF, 0xFE, 0xFE, 0xFC, 0xF8, 0xE0, 0x00, 0x00};
    set_tile(0, 0x88, cloud_tl_p0, zeros);
    set_tile(0, 0x89, cloud_tm_p0, zeros);
    set_tile(0, 0x8A, cloud_tr_p0, zeros);
    set_tile(0, 0x8B, cloud_bl_p0, zeros);
    set_tile(0, 0x8C, cloud_bm_p0, zeros);
    set_tile(0, 0x8D, cloud_br_p0, zeros);

    // Bush Tiles (0x8E: left, 0x8F: middle, 0x90: right)
    uint8_t bush_l_p0[8] = {0x00, 0x0E, 0x3F, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t bush_m_p0[8] = {0x1C, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t bush_r_p0[8] = {0x00, 0x70, 0xFC, 0xFE, 0xFF, 0xFF, 0xFF, 0xFF};
    uint8_t bush_l_p1[8] = {0x00, 0x0C, 0x33, 0x66, 0xCC, 0x99, 0x33, 0xFF};
    uint8_t bush_m_p1[8] = {0x18, 0x66, 0xCC, 0x99, 0x33, 0x66, 0xCC, 0xFF};
    uint8_t bush_r_p1[8] = {0x00, 0x30, 0xCC, 0x66, 0x33, 0x99, 0xCC, 0xFF};
    set_tile(0, 0x8E, bush_l_p0, bush_l_p1);
    set_tile(0, 0x8F, bush_m_p0, bush_m_p1);
    set_tile(0, 0x90, bush_r_p0, bush_r_p1);

    // Coin icon (Tile '$' / 0x24)
    uint8_t coin_p0[8] = {0x3C, 0x7E, 0x66, 0x66, 0x66, 0x66, 0x7E, 0x3C};
    uint8_t coin_p1[8] = {0x18, 0x3C, 0x24, 0x24, 0x24, 0x24, 0x3C, 0x18};
    set_tile(0, '$', coin_p0, coin_p1);

    // 3. Sprite Characters in Pattern Table 1:
    // Player Character (0x00: Head, 0x01: Body/Legs)
    uint8_t mario_head_p0[8] = {0x00, 0x1C, 0x3E, 0x3C, 0x7C, 0x7C, 0x38, 0x00};
    uint8_t mario_head_p1[8] = {0x1C, 0x3C, 0x7C, 0x7C, 0xFE, 0x3E, 0x7C, 0x1C};
    uint8_t mario_body_p0[8] = {0x3C, 0x7E, 0x7E, 0x3C, 0x3C, 0x66, 0xE7, 0x00};
    uint8_t mario_body_p1[8] = {0x18, 0x3C, 0x7E, 0x7E, 0x66, 0x66, 0x66, 0x00};
    set_tile(1, 0x00, mario_head_p0, mario_head_p1);
    set_tile(1, 0x01, mario_body_p0, mario_body_p1);

    // Goomba enemy (0x02: Head, 0x03: Feet)
    uint8_t goomba_h_p0[8] = {0x18, 0x3C, 0x7E, 0xDB, 0xFF, 0xFF, 0x7E, 0x3C};
    uint8_t goomba_h_p1[8] = {0x00, 0x18, 0x3C, 0x24, 0x00, 0x3C, 0x3C, 0x00};
    uint8_t goomba_f_p0[8] = {0x3C, 0x7E, 0xFF, 0xE7, 0xC3, 0x00, 0x00, 0x00};
    uint8_t goomba_f_p1[8] = {0x18, 0x3C, 0x7E, 0x00, 0x00, 0x00, 0x00, 0x00};
    set_tile(1, 0x02, goomba_h_p0, goomba_h_p1);
    set_tile(1, 0x03, goomba_f_p0, goomba_f_p1);

    // Copy tiles to pattern table 1 as well for convenient inspection
    for (int t = 0x80; t <= 0x90; t++)
    {
        for (int b = 0; b < 16; b++)
        {
            tblPattern[1][t * 16 + b] = tblPattern[0][t * 16 + b];
        }
    }

    // 4. Setup NES Palettes in Palette RAM ($3F00..$3F1F)
    // Universal background: $22 (NES Sky Blue)
    tblPalette[0x00] = 0x22;

    // Background Palette 0: Sky, Brick Brown ($27), Black ($0F), White ($30)
    tblPalette[0x01] = 0x27; tblPalette[0x02] = 0x0F; tblPalette[0x03] = 0x30;

    // Background Palette 1: Sky, Dark Green ($1A), Light Green ($2A), White ($30) (Pipes/Bushes)
    tblPalette[0x04] = 0x22; tblPalette[0x05] = 0x1A; tblPalette[0x06] = 0x2A; tblPalette[0x07] = 0x30;

    // Background Palette 2: Sky, White ($30), Light Blue ($12), Black ($0F) (Clouds/HUD)
    tblPalette[0x08] = 0x22; tblPalette[0x09] = 0x30; tblPalette[0x0A] = 0x12; tblPalette[0x0B] = 0x0F;

    // Background Palette 3: Sky, Gold/Yellow ($28), Red ($16), Black ($0F) (Coins/Blocks)
    tblPalette[0x0C] = 0x22; tblPalette[0x0D] = 0x28; tblPalette[0x0E] = 0x16; tblPalette[0x0F] = 0x0F;

    // Sprite Palettes:
    // Sprite 0: Player colors ($16 red, $27 brown, $30 white)
    tblPalette[0x10] = 0x22; tblPalette[0x11] = 0x16; tblPalette[0x12] = 0x27; tblPalette[0x13] = 0x30;
    // Sprite 1: Enemy colors ($27 brown, $37 orange, $0F black)
    tblPalette[0x14] = 0x22; tblPalette[0x15] = 0x27; tblPalette[0x16] = 0x37; tblPalette[0x17] = 0x0F;
    // Sprite 2: Coin colors ($28 gold, $38 yellow, $30 white)
    tblPalette[0x18] = 0x22; tblPalette[0x19] = 0x28; tblPalette[0x1A] = 0x38; tblPalette[0x1B] = 0x30;
    // Sprite 3: Misc/Powerup ($12 blue, $22 cyan, $30 white)
    tblPalette[0x1C] = 0x22; tblPalette[0x1D] = 0x12; tblPalette[0x1E] = 0x22; tblPalette[0x1F] = 0x30;

    // 5. Build Classic NES Scene in Nametable 0 (32 columns x 30 rows)
    std::memset(tblName[0], 0x00, 1024);

    auto print_text = [&](int row, int col, const std::string& str)
    {
        for (size_t i = 0; i < str.length() && (col + (int)i) < 32; i++)
        {
            tblName[0][row * 32 + col + i] = (uint8_t)str[i];
        }
    };

    // HUD banner
    print_text(1, 3, "MARIO");
    print_text(1, 18, "WORLD");
    print_text(1, 25, "TIME");
    print_text(2, 3, "002450");
    print_text(2, 11, "$x12");
    print_text(2, 19, "1-1");
    print_text(2, 26, "342");

    // Sky clouds
    int cloud_col = 8;
    tblName[0][5 * 32 + cloud_col + 0] = 0x88;
    tblName[0][5 * 32 + cloud_col + 1] = 0x89;
    tblName[0][5 * 32 + cloud_col + 2] = 0x8A;
    tblName[0][6 * 32 + cloud_col + 0] = 0x8B;
    tblName[0][6 * 32 + cloud_col + 1] = 0x8C;
    tblName[0][6 * 32 + cloud_col + 2] = 0x8D;

    int cloud2_col = 24;
    tblName[0][4 * 32 + cloud2_col + 0] = 0x88;
    tblName[0][4 * 32 + cloud2_col + 1] = 0x89;
    tblName[0][4 * 32 + cloud2_col + 2] = 0x8A;
    tblName[0][5 * 32 + cloud2_col + 0] = 0x8B;
    tblName[0][5 * 32 + cloud2_col + 1] = 0x8C;
    tblName[0][5 * 32 + cloud2_col + 2] = 0x8D;

    // Floating mystery bricks & coins
    tblName[0][12 * 32 + 5] = 0x81; // Brick
    tblName[0][12 * 32 + 6] = 0x82; // Question
    tblName[0][12 * 32 + 7] = 0x81; // Brick
    tblName[0][12 * 32 + 8] = 0x82; // Question
    tblName[0][12 * 32 + 9] = 0x81; // Brick

    tblName[0][8 * 32 + 16] = 0x82; // High question block

    // Green Warp Pipe (columns 20..21, rows 16..19)
    tblName[0][16 * 32 + 20] = 0x84; // Pipe top-left
    tblName[0][16 * 32 + 21] = 0x85; // Pipe top-right
    for (int r = 17; r <= 19; r++)
    {
        tblName[0][r * 32 + 20] = 0x86; // Pipe shaft-left
        tblName[0][r * 32 + 21] = 0x87; // Pipe shaft-right
    }

    // Bush near pipe (columns 23..25, row 19)
    tblName[0][19 * 32 + 23] = 0x8E;
    tblName[0][19 * 32 + 24] = 0x8F;
    tblName[0][19 * 32 + 25] = 0x90;

    // Solid ground bricks (rows 20..21)
    for (int col = 0; col < 32; col++)
    {
        tblName[0][20 * 32 + col] = 0x80;
        tblName[0][21 * 32 + col] = 0x80;
    }

    // Retro Emulator Title banner on bottom
    print_text(24, 2, "NES EMULATOR - 2C02 PPU DEMO");
    print_text(26, 4, "(C) 1985 NINTENDO / RETRO");

    // Attribute table setup ($23C0..$23FF) to color regions appropriately
    // Pipe and bush quadrant: Palette 1 (Green)
    // Row 16..19 corresponds to attribute rows 4..5
    tblName[0][0x3C0 + (4 * 8) + 5] = 0x55; // Palette 1 for 4x4 region around pipe
    tblName[0][0x3C0 + (4 * 8) + 6] = 0x55; // Palette 1 for bush

    // Question block quadrant: Palette 3 (Gold/Yellow)
    tblName[0][0x3C0 + (3 * 8) + 1] = 0xFF; // Palette 3 for row 12 question blocks
    tblName[0][0x3C0 + (3 * 8) + 2] = 0xFF;

    // HUD text: Palette 2 (White/Blue)
    for (int c = 0; c < 8; c++)
    {
        tblName[0][0x3C0 + c] = 0xAA; // Palette 2 for rows 0..3
    }

    // 6. Setup OAM Sprites (Player & Enemies)
    // Player Character standing near question block
    OAM[0].y = 19 * 8 - 16;  // Above ground
    OAM[0].id = 0x00;        // Mario head
    OAM[0].attribute = 0x00; // Sprite palette 0
    OAM[0].x = 7 * 8;

    OAM[1].y = 19 * 8 - 8;
    OAM[1].id = 0x01;        // Mario body
    OAM[1].attribute = 0x00;
    OAM[1].x = 7 * 8;

    // Goomba walking between Mario and Pipe
    OAM[2].y = 19 * 8 - 8;
    OAM[2].id = 0x02;        // Goomba head
    OAM[2].attribute = 0x01; // Sprite palette 1
    OAM[2].x = 14 * 8;

    // Floating golden coin above question block
    OAM[3].y = 10 * 8;
    OAM[3].id = '$';
    OAM[3].attribute = 0x02; // Sprite palette 2
    OAM[3].x = 6 * 8;

    // PPU Control settings: Background table 0 ($0000), Sprite table 1 ($1000)
    control.pattern_background = 0;
    control.pattern_sprite = 1;
    mask.render_background = 1;
    mask.render_sprites = 1;

    render_frame();
}
