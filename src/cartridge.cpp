#include <system/cartridge.h>
#include <fstream>
#include <iostream>

struct sHeader
{
    char name[4];
    uint8_t prg_rom_chunks;
    uint8_t chr_rom_chunks;
    uint8_t mapper1;
    uint8_t mapper2;
    uint8_t prg_ram_size;
    uint8_t tv_system1;
    uint8_t tv_system2;
    char unused[5];
};

Cartridge::Cartridge(const std::string& fileName)
{
    if (fileName.empty())
    {
        imageValid = false;
        return;
    }

    std::ifstream ifs(fileName, std::ifstream::binary);
    if (!ifs.is_open())
    {
        std::cerr << "Could not open ROM file: " << fileName << std::endl;
        imageValid = false;
        return;
    }

    sHeader header;
    ifs.read(reinterpret_cast<char*>(&header), sizeof(sHeader));

    // Check for "NES\x1A" magic bytes
    if (header.name[0] != 'N' || header.name[1] != 'E' ||
        header.name[2] != 'S' || header.name[3] != 0x1A)
    {
        std::cerr << "Invalid iNES ROM file header in " << fileName << std::endl;
        imageValid = false;
        return;
    }

    // Skip trainer if present (512 bytes)
    if (header.mapper1 & 0x04)
    {
        ifs.seekg(512, std::ios_base::cur);
    }

    // Determine mapper type and mirroring
    mapperID = ((header.mapper2 >> 4) << 4) | (header.mapper1 >> 4);
    mirror = (header.mapper1 & 0x01) ? VERTICAL : HORIZONTAL;

    nPRGBanks = header.prg_rom_chunks;
    vPRGMemory.resize(nPRGBanks * 16384);
    ifs.read(reinterpret_cast<char*>(vPRGMemory.data()), vPRGMemory.size());

    nCHRBanks = header.chr_rom_chunks;
    if (nCHRBanks == 0)
    {
        // Cartridge uses CHR-RAM (8KB)
        vCHRMemory.resize(8192, 0);
    }
    else
    {
        vCHRMemory.resize(nCHRBanks * 8192);
        ifs.read(reinterpret_cast<char*>(vCHRMemory.data()), vCHRMemory.size());
    }

    imageValid = true;
    std::cout << "Loaded ROM: " << fileName << " (PRG: " << (int)nPRGBanks 
              << "x16KB, CHR: " << (int)nCHRBanks << "x8KB, Mapper: " << (int)mapperID << ")\n";
}

Cartridge::~Cartridge()
{
}

void Cartridge::reset()
{
}

bool Cartridge::cpuRead(uint16_t addr, uint8_t& data)
{
    if (addr >= 0x8000 && addr <= 0xFFFF)
    {
        // Mapper 0 (NROM): 16KB mirrored or 32KB
        uint32_t mapped_addr = addr & (nPRGBanks > 1 ? 0x7FFF : 0x3FFF);
        if (mapped_addr < vPRGMemory.size())
        {
            data = vPRGMemory[mapped_addr];
            return true;
        }
    }
    return false;
}

bool Cartridge::cpuWrite(uint16_t addr, uint8_t data)
{
    // NROM has no PRG RAM writes by default
    return false;
}

bool Cartridge::ppuRead(uint16_t addr, uint8_t& data)
{
    if (addr <= 0x1FFF)
    {
        if (addr < vCHRMemory.size())
        {
            data = vCHRMemory[addr];
            return true;
        }
    }
    return false;
}

bool Cartridge::ppuWrite(uint16_t addr, uint8_t data)
{
    if (addr <= 0x1FFF)
    {
        // Writable if using CHR RAM (nCHRBanks == 0)
        if (nCHRBanks == 0 && addr < vCHRMemory.size())
        {
            vCHRMemory[addr] = data;
            return true;
        }
    }
    return false;
}
