#include <system/bus.h>

Bus::Bus()
{
    for (uint8_t& b : cpuRam)
    {
        b = 0x00;
    }

    cpu.ConnectBus(this);
    apu.connectBus(this);
}

Bus::~Bus()
{
}

void Bus::insertCartridge(const std::shared_ptr<Cartridge>& cartridge)
{
    cart = cartridge;
    ppu.connectCartridge(cartridge);
}

void Bus::reset()
{
    cpu.reset();
    ppu.reset();
    apu.reset();
    nSystemClockCounter = 0;
    dma_page = 0x00;
    dma_addr = 0x00;
    dma_data = 0x00;
    dma_transfer = false;
    dma_dummy = true;
}

void Bus::write(uint16_t address, uint8_t data)
{
    if (cart && cart->cpuWrite(address, data))
    {
        // Cartridge intercepted write
    }
    else if (address <= 0x1FFF)
    {
        // 2KB internal CPU RAM mirrored 4 times
        cpuRam[address & 0x07FF] = data;
    }
    else if (address >= 0x2000 && address <= 0x3FFF)
    {
        // PPU registers ($2000-$2007) mirrored across $2000-$3FFF
        ppu.cpuWrite(address & 0x0007, data);
    }
    else if (address == 0x4014)
    {
        // DMA transfer start
        dma_page = data;
        dma_addr = 0x00;
        dma_transfer = true;
    }
    else if ((address >= 0x4000 && address <= 0x4013) || address == 0x4015 || address == 0x4017)
    {
        // APU sound and status registers
        apu.cpuWrite(address, data);
    }
    else if (address == 0x4016)
    {
        // Controller strobe (snapshot current inputs into shift registers)
        controller_state[0] = controller[0];
        controller_state[1] = controller[1];
    }
}

uint8_t Bus::read(uint16_t address, bool readOnly)
{
    uint8_t data = 0x00;

    if (cart && cart->cpuRead(address, data))
    {
        // Cartridge read
        return data;
    }
    else if (address <= 0x1FFF)
    {
        // 2KB internal CPU RAM mirrored
        return cpuRam[address & 0x07FF];
    }
    else if (address >= 0x2000 && address <= 0x3FFF)
    {
        // PPU registers mirrored
        return ppu.cpuRead(address & 0x0007, readOnly);
    }
    else if (address == 0x4015)
    {
        // APU status register
        return apu.cpuRead(address, readOnly);
    }
    else if (address == 0x4016)
    {
        // Read Player 1 controller bit by bit
        data = (controller_state[0] & 0x80) > 0 ? 1 : 0;
        if (!readOnly)
        {
            controller_state[0] <<= 1;
        }
        return data;
    }
    else if (address == 0x4017)
    {
        // Read Player 2 controller bit by bit
        data = (controller_state[1] & 0x80) > 0 ? 1 : 0;
        if (!readOnly)
        {
            controller_state[1] <<= 1;
        }
        return data;
    }

    return 0x00;
}

void Bus::clock()
{
    // The PPU runs 3 times for every 1 CPU cycle
    ppu.clock();

    if (nSystemClockCounter % 3 == 0)
    {
        // Clock APU once per CPU cycle
        apu.clock();

        // Handle DMA transfer for sprite data
        if (dma_transfer)
        {
            if (dma_dummy)
            {
                if (nSystemClockCounter % 2 == 1)
                {
                    dma_dummy = false;
                }
            }
            else
            {
                if (nSystemClockCounter % 2 == 0)
                {
                    dma_data = read((dma_page << 8) | dma_addr);
                }
                else
                {
                    ppu.getOAMPtr()[dma_addr] = dma_data;
                    dma_addr++;
                    if (dma_addr == 0x00)
                    {
                        dma_transfer = false;
                        dma_dummy = true;
                    }
                }
            }
        }
        else
        {
            // Service pending interrupts on instruction boundaries (NMI takes priority over IRQ)
            if (ppu.nmi && cpu.complete())
            {
                ppu.nmi = false;
                cpu.nmi();
            }
            else if (apu.irq() && !(cpu.status & cpu6502::I) && cpu.complete())
            {
                cpu.irq();
            }
            else
            {
                cpu.clock();
            }
        }
    }

    nSystemClockCounter++;
}