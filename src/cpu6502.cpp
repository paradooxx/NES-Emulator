#include <system/cpu6502.h>
#include <system/bus.h>

#define STACK(SP) 0x0100 + SP

cpu6502::cpu6502()
{
    using a = cpu6502;
	lookupTable = 
	{
		{ "BRK", &a::BRK, &a::IMM, 7 },{ "ORA", &a::ORA, &a::IDX, 6 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 3 },{ "ORA", &a::ORA, &a::ZP0, 3 },{ "ASL", &a::ASL, &a::ZP0, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "PHP", &a::PHP, &a::IMP, 3 },{ "ORA", &a::ORA, &a::IMM, 2 },{ "ASL", &a::ASL, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::NOP, &a::IMP, 4 },{ "ORA", &a::ORA, &a::ABS, 4 },{ "ASL", &a::ASL, &a::ABS, 6 },{ "???", &a::XXX, &a::IMP, 6 },
		{ "BPL", &a::BPL, &a::REL, 2 },{ "ORA", &a::ORA, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 4 },{ "ORA", &a::ORA, &a::ZPX, 4 },{ "ASL", &a::ASL, &a::ZPX, 6 },{ "???", &a::XXX, &a::IMP, 6 },{ "CLC", &a::CLC, &a::IMP, 2 },{ "ORA", &a::ORA, &a::ABY, 4 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 7 },{ "???", &a::NOP, &a::IMP, 4 },{ "ORA", &a::ORA, &a::ABX, 4 },{ "ASL", &a::ASL, &a::ABX, 7 },{ "???", &a::XXX, &a::IMP, 7 },
		{ "JSR", &a::JSR, &a::ABS, 6 },{ "AND", &a::AND, &a::IDX, 6 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "BIT", &a::BIT, &a::ZP0, 3 },{ "AND", &a::AND, &a::ZP0, 3 },{ "ROL", &a::ROL, &a::ZP0, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "PLP", &a::PLP, &a::IMP, 4 },{ "AND", &a::AND, &a::IMM, 2 },{ "ROL", &a::ROL, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "BIT", &a::BIT, &a::ABS, 4 },{ "AND", &a::AND, &a::ABS, 4 },{ "ROL", &a::ROL, &a::ABS, 6 },{ "???", &a::XXX, &a::IMP, 6 },
		{ "BMI", &a::BMI, &a::REL, 2 },{ "AND", &a::AND, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 4 },{ "AND", &a::AND, &a::ZPX, 4 },{ "ROL", &a::ROL, &a::ZPX, 6 },{ "???", &a::XXX, &a::IMP, 6 },{ "SEC", &a::SEC, &a::IMP, 2 },{ "AND", &a::AND, &a::ABY, 4 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 7 },{ "???", &a::NOP, &a::IMP, 4 },{ "AND", &a::AND, &a::ABX, 4 },{ "ROL", &a::ROL, &a::ABX, 7 },{ "???", &a::XXX, &a::IMP, 7 },
		{ "RTI", &a::RTI, &a::IMP, 6 },{ "EOR", &a::EOR, &a::IDX, 6 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 3 },{ "EOR", &a::EOR, &a::ZP0, 3 },{ "LSR", &a::LSR, &a::ZP0, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "PHA", &a::PHA, &a::IMP, 3 },{ "EOR", &a::EOR, &a::IMM, 2 },{ "LSR", &a::LSR, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "JMP", &a::JMP, &a::ABS, 3 },{ "EOR", &a::EOR, &a::ABS, 4 },{ "LSR", &a::LSR, &a::ABS, 6 },{ "???", &a::XXX, &a::IMP, 6 },
		{ "BVC", &a::BVC, &a::REL, 2 },{ "EOR", &a::EOR, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 4 },{ "EOR", &a::EOR, &a::ZPX, 4 },{ "LSR", &a::LSR, &a::ZPX, 6 },{ "???", &a::XXX, &a::IMP, 6 },{ "CLI", &a::CLI, &a::IMP, 2 },{ "EOR", &a::EOR, &a::ABY, 4 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 7 },{ "???", &a::NOP, &a::IMP, 4 },{ "EOR", &a::EOR, &a::ABX, 4 },{ "LSR", &a::LSR, &a::ABX, 7 },{ "???", &a::XXX, &a::IMP, 7 },
		{ "RTS", &a::RTS, &a::IMP, 6 },{ "ADC", &a::ADC, &a::IDX, 6 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 3 },{ "ADC", &a::ADC, &a::ZP0, 3 },{ "ROR", &a::ROR, &a::ZP0, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "PLA", &a::PLA, &a::IMP, 4 },{ "ADC", &a::ADC, &a::IMM, 2 },{ "ROR", &a::ROR, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "JMP", &a::JMP, &a::IND, 5 },{ "ADC", &a::ADC, &a::ABS, 4 },{ "ROR", &a::ROR, &a::ABS, 6 },{ "???", &a::XXX, &a::IMP, 6 },
		{ "BVS", &a::BVS, &a::REL, 2 },{ "ADC", &a::ADC, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 4 },{ "ADC", &a::ADC, &a::ZPX, 4 },{ "ROR", &a::ROR, &a::ZPX, 6 },{ "???", &a::XXX, &a::IMP, 6 },{ "SEI", &a::SEI, &a::IMP, 2 },{ "ADC", &a::ADC, &a::ABY, 4 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 7 },{ "???", &a::NOP, &a::IMP, 4 },{ "ADC", &a::ADC, &a::ABX, 4 },{ "ROR", &a::ROR, &a::ABX, 7 },{ "???", &a::XXX, &a::IMP, 7 },
		{ "???", &a::NOP, &a::IMP, 2 },{ "STA", &a::STA, &a::IDX, 6 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 6 },{ "STY", &a::STY, &a::ZP0, 3 },{ "STA", &a::STA, &a::ZP0, 3 },{ "STX", &a::STX, &a::ZP0, 3 },{ "???", &a::XXX, &a::IMP, 3 },{ "DEY", &a::DEY, &a::IMP, 2 },{ "???", &a::NOP, &a::IMP, 2 },{ "TXA", &a::TXA, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "STY", &a::STY, &a::ABS, 4 },{ "STA", &a::STA, &a::ABS, 4 },{ "STX", &a::STX, &a::ABS, 4 },{ "???", &a::XXX, &a::IMP, 4 },
		{ "BCC", &a::BCC, &a::REL, 2 },{ "STA", &a::STA, &a::IDY, 6 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 6 },{ "STY", &a::STY, &a::ZPX, 4 },{ "STA", &a::STA, &a::ZPX, 4 },{ "STX", &a::STX, &a::ZPY, 4 },{ "???", &a::XXX, &a::IMP, 4 },{ "TYA", &a::TYA, &a::IMP, 2 },{ "STA", &a::STA, &a::ABY, 5 },{ "TXS", &a::TXS, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 5 },{ "???", &a::NOP, &a::IMP, 5 },{ "STA", &a::STA, &a::ABX, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "???", &a::XXX, &a::IMP, 5 },
		{ "LDY", &a::LDY, &a::IMM, 2 },{ "LDA", &a::LDA, &a::IDX, 6 },{ "LDX", &a::LDX, &a::IMM, 2 },{ "???", &a::XXX, &a::IMP, 6 },{ "LDY", &a::LDY, &a::ZP0, 3 },{ "LDA", &a::LDA, &a::ZP0, 3 },{ "LDX", &a::LDX, &a::ZP0, 3 },{ "???", &a::XXX, &a::IMP, 3 },{ "TAY", &a::TAY, &a::IMP, 2 },{ "LDA", &a::LDA, &a::IMM, 2 },{ "TAX", &a::TAX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "LDY", &a::LDY, &a::ABS, 4 },{ "LDA", &a::LDA, &a::ABS, 4 },{ "LDX", &a::LDX, &a::ABS, 4 },{ "???", &a::XXX, &a::IMP, 4 },
		{ "BCS", &a::BCS, &a::REL, 2 },{ "LDA", &a::LDA, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 5 },{ "LDY", &a::LDY, &a::ZPX, 4 },{ "LDA", &a::LDA, &a::ZPX, 4 },{ "LDX", &a::LDX, &a::ZPY, 4 },{ "???", &a::XXX, &a::IMP, 4 },{ "CLV", &a::CLV, &a::IMP, 2 },{ "LDA", &a::LDA, &a::ABY, 4 },{ "TSX", &a::TSX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 4 },{ "LDY", &a::LDY, &a::ABX, 4 },{ "LDA", &a::LDA, &a::ABX, 4 },{ "LDX", &a::LDX, &a::ABY, 4 },{ "???", &a::XXX, &a::IMP, 4 },
		{ "CPY", &a::CPY, &a::IMM, 2 },{ "CMP", &a::CMP, &a::IDX, 6 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "CPY", &a::CPY, &a::ZP0, 3 },{ "CMP", &a::CMP, &a::ZP0, 3 },{ "DEC", &a::DEC, &a::ZP0, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "INY", &a::INY, &a::IMP, 2 },{ "CMP", &a::CMP, &a::IMM, 2 },{ "DEX", &a::DEX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 2 },{ "CPY", &a::CPY, &a::ABS, 4 },{ "CMP", &a::CMP, &a::ABS, 4 },{ "DEC", &a::DEC, &a::ABS, 6 },{ "???", &a::XXX, &a::IMP, 6 },
		{ "BNE", &a::BNE, &a::REL, 2 },{ "CMP", &a::CMP, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 4 },{ "CMP", &a::CMP, &a::ZPX, 4 },{ "DEC", &a::DEC, &a::ZPX, 6 },{ "???", &a::XXX, &a::IMP, 6 },{ "CLD", &a::CLD, &a::IMP, 2 },{ "CMP", &a::CMP, &a::ABY, 4 },{ "NOP", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 7 },{ "???", &a::NOP, &a::IMP, 4 },{ "CMP", &a::CMP, &a::ABX, 4 },{ "DEC", &a::DEC, &a::ABX, 7 },{ "???", &a::XXX, &a::IMP, 7 },
		{ "CPX", &a::CPX, &a::IMM, 2 },{ "SBC", &a::SBC, &a::IDX, 6 },{ "???", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "CPX", &a::CPX, &a::ZP0, 3 },{ "SBC", &a::SBC, &a::ZP0, 3 },{ "INC", &a::INC, &a::ZP0, 5 },{ "???", &a::XXX, &a::IMP, 5 },{ "INX", &a::INX, &a::IMP, 2 },{ "SBC", &a::SBC, &a::IMM, 2 },{ "NOP", &a::NOP, &a::IMP, 2 },{ "???", &a::SBC, &a::IMP, 2 },{ "CPX", &a::CPX, &a::ABS, 4 },{ "SBC", &a::SBC, &a::ABS, 4 },{ "INC", &a::INC, &a::ABS, 6 },{ "???", &a::XXX, &a::IMP, 6 },
		{ "BEQ", &a::BEQ, &a::REL, 2 },{ "SBC", &a::SBC, &a::IDY, 5 },{ "???", &a::XXX, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 8 },{ "???", &a::NOP, &a::IMP, 4 },{ "SBC", &a::SBC, &a::ZPX, 4 },{ "INC", &a::INC, &a::ZPX, 6 },{ "???", &a::XXX, &a::IMP, 6 },{ "SED", &a::SED, &a::IMP, 2 },{ "SBC", &a::SBC, &a::ABY, 4 },{ "NOP", &a::NOP, &a::IMP, 2 },{ "???", &a::XXX, &a::IMP, 7 },{ "???", &a::NOP, &a::IMP, 4 },{ "SBC", &a::SBC, &a::ABX, 4 },{ "INC", &a::INC, &a::ABX, 7 },{ "???", &a::XXX, &a::IMP, 7 },
	};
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

uint8_t cpu6502::getFlag(cpuFlags flag)
{
    return((status & flag) > 0) ? 1 : 0;
}

void cpu6502::setFlag(cpuFlags flag, bool v)
{
    if(v)
    {
        status |= flag;
    }
    else
    {
        status &= ~flag;
    }
}

void cpu6502::clock()
{
    if(cycles == 0)
    {
        opcode = read(PC++);
        setFlag(U, true);

        // getting cycles and calling functions from lookup table
        cycles = lookupTable[opcode].cycles;
        uint8_t addr_additional_cycle = (this->*lookupTable[opcode].addressingMode)();
        uint8_t op_additional_cycle = (this->*lookupTable[opcode].operateMode)();

        // Add extra cycles if addressing mode and instruction both require it
        cycles += (addr_additional_cycle & op_additional_cycle);

        setFlag(U, true);
    }
    cycles--;
}

void cpu6502::reset()
{
    addr_abs = 0xfffc;
    uint16_t low = read(addr_abs + 0);
    uint16_t high = read(addr_abs + 1);

    PC = (high << 8) | low;

    A = 0;
    X = 0;
    Y = 0;
    SP = 0xfd;
    status = 0x00 | U | I;

    addr_abs = 0x0000;
    addr_rel = 0x0000;
    fetchedData = 0x00;

    cycles = 8;
}

void cpu6502::irq()
{
    if(getFlag(I) == 0)
    {
        write(STACK(SP--), (PC >> 8) & 0x00ff);
        write(STACK(SP--), PC & 0x00ff);

        setFlag(B, 0);
        setFlag(U, 1);
        setFlag(I, 1);
        write(STACK(SP--), status);

        addr_abs = 0xfffe;
        uint16_t low = read(addr_abs + 0);
        uint16_t high = read(addr_abs + 1);
        PC = (high << 8) | low;

        cycles = 7;
    }
}

void cpu6502::nmi()
{
    write(STACK(SP--), (PC >> 8) & 0x00ff);
    write(STACK(SP--), PC & 0x00ff);

    setFlag(B, 0);
    setFlag(U, 1);
    setFlag(I, 1);
    write(STACK(SP--), status);

    addr_abs = 0xfffa;
    uint16_t low = read(addr_abs + 0);
    uint16_t high = read(addr_abs + 1);
    PC = (high << 8) | low;

    cycles = 8;
}

// addressing modes implemention
uint8_t cpu6502::ABS()
{
    uint16_t low = read(PC++);
    uint16_t high = read(PC++);

    addr_abs = (high << 8) | low;
    return 0;
}

uint8_t cpu6502::ABX()
{
    uint16_t low = read(PC++);
    uint16_t high = read(PC++);

    addr_abs = (high << 8) | low;
    addr_abs += X;

    // if the address is in a new page we may require another clock cycle
    if((addr_abs & 0xff00) != (high << 8))
    {
        return 1;
    }
    return 0;
}

uint8_t cpu6502::ABY()
{
    uint16_t low = read(PC++);
    uint16_t high = read(PC++);

    addr_abs = (high << 8) | low;
    addr_abs += Y;

    if((addr_abs & 0xff00) != (high << 8))
    {
        return 1;
    }
    return 0;
}

uint8_t cpu6502::IMM()
{
    addr_abs = PC++;
    return 0;
}

uint8_t cpu6502::IMP()
{
    fetchedData = A;
    return 0;
}

uint8_t cpu6502::IND()
{
    uint16_t ptr_low = read(PC++);
    uint16_t ptr_high = read(PC++);

    uint16_t ptr_addr = (ptr_high << 8) | ptr_low;

    if(ptr_low == 0x00ff)
    {
        addr_abs = read(ptr_addr & 0xff00) | read(ptr_addr + 0);
    }
    else
    {
        addr_abs = read(ptr_addr + 1) << 8 | read(ptr_addr + 0);
    }
    return 0;
}

uint8_t cpu6502::IDX()
{
    uint16_t t = read(PC++);
    uint16_t low = read((uint16_t)(t + (uint16_t)X) & 0x00ff);
    uint16_t high = read((uint16_t)(t + (uint16_t)X + 1) & 0x00ff);
    addr_abs = (high << 8) | low;
    return 0;
}

uint8_t cpu6502::IDY()
{
    uint16_t t = read(PC++);
    uint16_t low = read(t & 0x00ff);
    uint16_t high = read((t  + 1) & 0x00ff);

    addr_abs = (high << 8) | low;
    addr_abs += Y;

    if((addr_abs & 0xff00) != (high << 8))
    {
        return 1;
    }
    return 0;
}

uint8_t cpu6502::REL()
{
    addr_rel = read(PC++);

    if(addr_rel & 0x80)
    {
        addr_rel |= 0xff00;
    }
    return 0;
}

uint8_t cpu6502::ZP0()
{
    addr_abs = read(PC++);
    addr_abs &= 0x00ff;
    return 0;
}

uint8_t cpu6502::ZPX()
{
    addr_abs = read(PC++) + X;
    addr_abs &= 0x00ff;
    return 0;
}

uint8_t cpu6502::ZPY()
{
    addr_abs = read(PC++) + Y;
    addr_abs &= 0x00ff;
    return 0;
}

uint8_t cpu6502::fetch()
{
    if(!(lookupTable[opcode].addressingMode == &cpu6502::IMP))
    {
        fetchedData = read(addr_abs);
    }
    return fetchedData;
}


#pragma region Opcodes
// opcodes

uint8_t cpu6502::ADC()
{
    fetch();
    temp = (uint16_t)A + (uint16_t)fetchedData + (uint16_t)getFlag(C);
    setFlag(C, temp > 255);
    setFlag(Z, (temp & 0x00ff) == 0);
    setFlag(V, (~((uint16_t)A ^ (uint16_t)fetchedData) & ((uint16_t)A ^ (uint16_t)temp)) & 0x0080);
    setFlag(N, temp & 0x80);
    A = temp & 0x00ff;
    return 1;
}

uint8_t cpu6502::AND()
{
    fetch();
    A = A & fetchedData;
    setFlag(Z, A == 0x00);
    setFlag(N, A & 0x80);
    return 1;
}

uint8_t cpu6502::ASL()
{
    fetch();
    temp = (uint16_t)fetchedData << 1;
    setFlag(C, (temp & 0xff00) > 0);
    setFlag(Z, (temp & 0x00ff) == 0x00);
    setFlag(N, temp & 0x80);

    if(lookupTable[opcode].addressingMode == &cpu6502::IMP)
    {
        A = temp & 0x00ff;
    }
    else
    {
        write(addr_abs, temp & 0x00ff);
    }
    return 0;
}

uint8_t cpu6502::BCC()
{
    if(getFlag(C) == 0)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BCS()
{
    if(getFlag(C) == 1)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BEQ()
{
    if(getFlag(Z) == 1)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BIT()
{
    fetch();
    temp = A & fetchedData;
    setFlag(Z, (temp & 0x00FF) == 0);
    setFlag(V, (fetchedData & (1 << 6)) != 0);
    setFlag(N, (fetchedData & (1 << 7)) != 0);
    return 0;
}

uint8_t cpu6502::BMI()
{
    if(getFlag(N) == 1)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BNE()
{
    if(getFlag(Z) == 0)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BPL()
{
    if(getFlag(N) == 0)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BRK()
{
    PC++;
    setFlag(I, 1);
    write(STACK(SP--), (PC >> 8) & 0x00ff);
    write(STACK(SP--), PC & 0x00ff);

    setFlag(B, 1);
    write(STACK(SP--), status);
    setFlag(B, 0);

    PC = (uint16_t)read(0xfffe) | ((uint16_t)read(0xffff) << 8);
    return 0;
}

uint8_t cpu6502::BVC()
{
    if(getFlag(V) == 0)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::BVS()
{
    if(getFlag(V) == 1)
    {
        cycles++;
        addr_abs = PC + addr_rel;
        if((addr_abs & 0xff00) != (PC & 0xff00))
        {
            cycles++;
        }
        PC = addr_abs;
    }
    return 0;
}

uint8_t cpu6502::CLC()
{
    setFlag(C, false);
    return 0;
}

uint8_t cpu6502::CLD()
{
    setFlag(D, false);
    return 0;
}

uint8_t cpu6502::CLI()
{
    setFlag(I, false);
    return 0;
}

uint8_t cpu6502::CLV()
{
    setFlag(V, false);
    return 0;
}

uint8_t cpu6502::CMP()
{
    fetch();
    temp = (uint16_t)A - (uint16_t)fetchedData;
    setFlag(C, A >= fetchedData);
    setFlag(Z, (temp & 0x00ff) == 0x0000);
    setFlag(N, temp & 0x0080);
    return 1;
}

uint8_t cpu6502::CPX()
{
    fetch();
    temp = (uint16_t)X - (uint16_t)fetchedData;
    setFlag(C, X >= fetchedData);
    setFlag(Z, (temp & 0x00ff) == 0x0000);
    setFlag(N, temp & 0x0080);
    return 1;
}

uint8_t cpu6502::CPY()
{
    fetch();
    temp = (uint16_t)Y - (uint16_t)fetchedData;
    setFlag(C, Y >= fetchedData);
    setFlag(Z, (temp & 0x00ff) == 0x0000);
    setFlag(N, temp & 0x0080);
    return 1;
}

uint8_t cpu6502::DEC()
{
    fetch();
    temp = fetchedData - 1;
    write(addr_abs, temp & 0x00ff);
    setFlag(Z, (temp & 0x00ff) == 0x0000);
    setFlag(N, temp & 0x0080);
    return 0;
}

uint8_t cpu6502::DEX()
{
    X--;
    setFlag(Z, X == 0x00);
    setFlag(N, X & 0x80);
    return 0;
}

uint8_t cpu6502::DEY()
{
    Y--;
    setFlag(Z, Y == 0x00);
    setFlag(N, Y & 0x80);
    return 0;
}

uint8_t cpu6502::EOR()
{
    fetch();
    A = A ^ fetchedData;
    setFlag(Z, A == 0x00);
    setFlag(N, A & 0x80);
    return 0;
}

uint8_t cpu6502::INC()
{
	fetch();
	temp = fetchedData + 1;
	write(addr_abs, temp & 0x00FF);
	setFlag(Z, (temp & 0x00FF) == 0x0000);
	setFlag(N, temp & 0x0080);
	return 0;
}

uint8_t cpu6502::INX()
{
	X++;
	setFlag(Z, X == 0x00);
	setFlag(N, X & 0x80);
	return 0;
}

uint8_t cpu6502::INY()
{
	Y++;
	setFlag(Z, Y == 0x00);
	setFlag(N, Y & 0x80);
	return 0;
}

uint8_t cpu6502::JMP()
{
	PC = addr_abs;
	return 0;
}

uint8_t cpu6502::JSR()
{
	PC--;
	write(STACK(SP--), (PC >> 8) & 0x00FF);
	write(STACK(SP--), PC & 0x00FF);

	PC = addr_abs;
	return 0;
}

uint8_t cpu6502::LDA()
{
    fetch();
    A = fetchedData;
    setFlag(Z, A == 0x00);
	setFlag(N, A & 0x80);
    return 1;
}

uint8_t cpu6502::LDX()
{
    fetch();
    X = fetchedData;
    setFlag(Z, X == 0x00);
	setFlag(N, X & 0x80);
    return 1;
}

uint8_t cpu6502::LDY()
{
    fetch();
    Y = fetchedData;
    setFlag(Z, Y == 0x00);
	setFlag(N, Y & 0x80);
    return 1;
}

uint8_t cpu6502::LSR()
{
    fetch();
    setFlag(C, fetchedData & 0x0001);
    temp = fetchedData >> 1;
    setFlag(Z, (temp & 0x00ff) == 0x0000);
    setFlag(N, temp & 0x0080);
    if(lookupTable[opcode].addressingMode == &cpu6502::IMP)
    {
        A = temp & 0x00ff;
    }
    else
    {
        write(addr_abs, temp & 0x00ff);
    }
    return 0;
}

uint8_t cpu6502::NOP()
{
    switch (opcode) 
    {
        case 0x1C:
        case 0x3C:
        case 0x5C:
        case 0x7C:
        case 0xDC:
        case 0xFC:
            return 1;
            break;
    }
    return 0;
}

uint8_t cpu6502::ORA()
{
    fetch();
    A = A | fetchedData;
    setFlag(Z, A == 0x00);
    setFlag(N, A & 0x80);
    return 0;
}

uint8_t cpu6502::PHA()
{
    write(STACK(SP--), A);
    return 0;
}

uint8_t cpu6502::PHP()
{
    // Push status with B and U bits set onto stack
    write(STACK(SP--), status | B | U);
    return 0;
}

uint8_t cpu6502::PLA()
{
    A = read(STACK(++SP));
    setFlag(Z, A == 0x00);
    setFlag(N, A & 0x80);
    return 0;
}

uint8_t cpu6502::PLP()
{
    status = read(STACK(++SP));
    status &= ~B;
    status |= U;
    return 0;
}

uint8_t cpu6502::ROL()
{
    fetch();
    temp = (uint16_t)(fetchedData << 1) | getFlag(C);
    setFlag(C, temp & 0xff00);
	setFlag(Z, (temp & 0x00ff) == 0x0000);
	setFlag(N, temp & 0x0080);
	if (lookupTable[opcode].addressingMode == &cpu6502::IMP)
		A = temp & 0x00ff;
	else
		write(addr_abs, temp & 0x00ff);
	return 0;
}

uint8_t cpu6502::ROR()
{
    fetch();
    temp = (uint16_t)(getFlag(C) << 7) | (fetchedData >> 1);
    setFlag(C, fetchedData & 0x01);
	setFlag(Z, (temp & 0x00ff) == 0x0000);
	setFlag(N, temp & 0x0080);
	if (lookupTable[opcode].addressingMode == &cpu6502::IMP)
		A = temp & 0x00ff;
	else
		write(addr_abs, temp & 0x00ff);
	return 0;
}

uint8_t cpu6502::RTI()
{
    status = read(STACK(++SP));
    status &= ~B;
    status |= U;
    PC = (uint16_t)read(STACK(++SP));
    PC |= (uint16_t)read(STACK(++SP)) << 8;
    return 0;
}

uint8_t cpu6502::RTS()
{
    PC = (uint16_t)read(STACK(++SP));
    PC |= (uint16_t)read(STACK(++SP)) << 8;
    PC++;
    return 0;
}

uint8_t cpu6502::SBC()
{
    fetch();
    uint16_t invertedValue = ((uint16_t)fetchedData) ^ 0x00ff;
    temp = (uint16_t)A + invertedValue + (uint16_t)getFlag(C);
    setFlag(C, temp > 255);
    setFlag(Z, (temp & 0x00ff) == 0);
    setFlag(V, ((uint16_t)temp ^ (uint16_t)invertedValue) & ((uint16_t)A ^ temp) & 0x0080);
    setFlag(N, temp & 0x0080);
    A = temp & 0x00ff;
    return 1;
}

uint8_t cpu6502::SEC()
{
    setFlag(C, 1);
    return 0;
}

uint8_t cpu6502::SED()
{
    setFlag(D, 1);
    return 0;
}

uint8_t cpu6502::SEI()
{
    setFlag(I, 1);
    return 0;
}

uint8_t cpu6502::STA()
{
    write(addr_abs, A);
    return 0;
}

uint8_t cpu6502::STX()
{
    write(addr_abs, X);
    return 0;
}

uint8_t cpu6502::STY()
{
    write(addr_abs, Y);
    return 0;
}

uint8_t cpu6502::TAX()
{
    X = A;
    setFlag(Z, X == 0x00);
    setFlag(N, X & 0x80);
    return 0;
}

uint8_t cpu6502::TAY()
{
    Y = A;
    setFlag(Z, Y == 0x00);
    setFlag(N, Y & 0x80);
    return 0;
}

uint8_t cpu6502::TSX()
{
    X = SP;
    setFlag(Z, X == 0x00);
    setFlag(N, X & 0x80);
    return 0;
}

uint8_t cpu6502::TXA()
{
    A = X;
    setFlag(Z, A == 0x00);
    setFlag(N, A & 0x80);
    return 0;
}

uint8_t cpu6502::TXS()
{
    SP = X;
    return 0;
}

uint8_t cpu6502::TYA()
{
    A = Y;
    setFlag(Z, A == 0x00);
    setFlag(N, A & 0x80);
    return 0;
}

uint8_t cpu6502::XXX()
{
    return 0;
}

#pragma endregion

std::map<uint16_t, std::string> cpu6502::disassemble(uint16_t start, uint16_t stop)
{
    uint32_t addr = start;
    uint8_t value = 0x00 , low = 0x00, high = 0x00;
    std::map<uint16_t, std::string> mapLines;
    uint16_t line_addr = 0;

    auto hex = [](uint32_t n, uint8_t d)
    {
        std::string s(d, '0');
        for(int i = d - 1 ; i >= 0 ; i--, n >>= 4)
        {
            s[i] = "0123456789ABCDEF"[n & 0xf];
        }
        return s;
    };

    while(addr <= (uint32_t)stop)
    {
        line_addr = addr;
        std::string sInst = "$" + hex(addr, 4) + ": ";
        
        uint8_t opcode = bus->read(addr, true); 
        addr++;
        sInst += lookupTable[opcode].name + " ";

        if(lookupTable[opcode].addressingMode == &cpu6502::IMP)
        {
            sInst += " {IMP}";
        }
        else if (lookupTable[opcode].addressingMode == &cpu6502::IMM)
        {
            value = bus->read(addr, true);
            addr++;
            sInst += "$" + hex(value, 2) + " {IMM}";
        }
        else if (lookupTable[opcode].addressingMode == &cpu6502::ZP0)
		{
			low = bus->read(addr, true); addr++;
			high = 0x00;												
			sInst += "$" + hex(low, 2) + " {ZP0}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::ZPX)
		{
			low = bus->read(addr, true); addr++;
			high = 0x00;														
			sInst += "$" + hex(low, 2) + ", X {ZPX}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::ZPY)
		{
			low = bus->read(addr, true); addr++;
			high = 0x00;														
			sInst += "$" + hex(low, 2) + ", Y {ZPY}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::IDX)
		{
			low = bus->read(addr, true); addr++;
			high = 0x00;								
			sInst += "($" + hex(low, 2) + ", X) {IZX}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::IDY)
		{
			low = bus->read(addr, true); addr++;
			high = 0x00;								
			sInst += "($" + hex(low, 2) + "), Y {IZY}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::ABS)
		{
			low = bus->read(addr, true); addr++;
			high = bus->read(addr, true); addr++;
			sInst += "$" + hex((uint16_t)(high << 8) | low, 4) + " {ABS}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::ABX)
		{
			low = bus->read(addr, true); addr++;
			high = bus->read(addr, true); addr++;
			sInst += "$" + hex((uint16_t)(high << 8) | low, 4) + ", X {ABX}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::ABY)
		{
			low = bus->read(addr, true); addr++;
			high = bus->read(addr, true); addr++;
			sInst += "$" + hex((uint16_t)(high << 8) | low, 4) + ", Y {ABY}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::IND)
		{
			low = bus->read(addr, true); addr++;
			high = bus->read(addr, true); addr++;
			sInst += "($" + hex((uint16_t)(high << 8) | low, 4) + ") {IND}";
		}
		else if (lookupTable[opcode].addressingMode == &cpu6502::REL)
		{
			value = bus->read(addr, true); addr++;
			sInst += "$" + hex(value, 2) + " [$" + hex(addr + value, 4) + "] {REL}";
		}
		mapLines[line_addr] = sInst;
	}

	return mapLines;
}
