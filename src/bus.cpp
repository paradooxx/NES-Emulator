#include "header/bus.h"

Bus::Bus()
{
    for(uint8_t &i : ram)
    {
        i = 0x00;
    }
    
    cpu.ConnectBus(this);
}

Bus::~Bus()
{

}

void Bus::write(uint16_t address, uint8_t data)
{
    if(address >= 0x0000 && address <= 0xFFFF)
    {
        ram[address] = data;
    }
}

uint8_t Bus::read(uint16_t address, bool readOnly = false)
{
    if(address >= 0x0000 && address <= 0xFFFF)
    {
        return ram[address];
    }
    return 0x00;
}