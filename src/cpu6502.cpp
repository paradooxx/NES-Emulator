#include "header/cpu6502.h"

cpu6502::cpu6502()
{
    ConnectBus(bus);
}

cpu6502::~cpu6502()
{

}

uint8_t cpu6502::read(uint16_t address)
{
    return bus->read(address, false);
}

void cpu6502::write(uint16_t address, uint8_t data)
{
    bus->write(address, data);
}