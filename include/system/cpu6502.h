#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <map>

class Bus;

class cpu6502
{
public:
    cpu6502();
    ~cpu6502();

    void ConnectBus(Bus* b)
    {
        bus = b;
    }

    std::map<uint16_t, std::string> disassemble(uint16_t start, uint16_t stop);

    enum cpuFlags
    {
        C = (1 << 0), // carry
        Z = (1 << 1), // zero
        I = (1 << 2), // interrupt disable
        D = (1 << 3), // decimal mode
        B = (1 << 4), // break
        U = (1 << 5), // unused
        V = (1 << 6), // overflow
        N = (1 << 7), // negative result 
    };

    uint8_t A = 0x00;
    uint8_t X = 0x00;
    uint8_t Y = 0x00;
    uint8_t SP = 0x00;
    uint8_t status = 0x00;
    uint16_t PC = 0x0000;

    void clock();
    void reset();
    void irq(); // interrupt request
    void nmi(); // non maskable interrupt signal
    bool complete() const { return cycles == 0; }

    uint8_t fetch();

    // addressing modes
    uint8_t ABS(); // absoulute
    uint8_t ABX(); // absolute x
    uint8_t ABY(); // absolute y
    uint8_t IMM(); // immediate
    uint8_t IMP(); // implied
    uint8_t IND(); // indirect
    uint8_t IDX(); // indirect x
    uint8_t IDY(); // indirect y
    uint8_t REL(); // relative
    uint8_t ZP0(); // zero page
    uint8_t ZPX(); // zero page x
    uint8_t ZPY(); // zero page y

    // op codes
    uint8_t ADC(); // Add with carry
    uint8_t AND(); // AND with accumulator
    uint8_t ASL(); // Arithmetic shift left
    uint8_t BCC(); // Branch on carry clear
    uint8_t BCS(); // Branch on carry set
    uint8_t BEQ(); // Branch on equal (zero set)
    uint8_t BIT(); // Bit test
    uint8_t BMI(); // Branch on minus (negative set)
    uint8_t BNE(); // Branch on not equal (zero clear)
    uint8_t BPL(); // Branch on plus (negative clear)
    uint8_t BRK(); // Break / interrupt
    uint8_t BVC(); // Branch on overflow clear
    uint8_t BVS(); // Branch on overflow set
    uint8_t CLC(); // Clear carry
    uint8_t CLD(); // Clear decimal
    uint8_t CLI(); // Clear interrupt disable
    uint8_t CLV(); // Clear overflow
    uint8_t CMP(); // Compare with accumulator
    uint8_t CPX(); // Compare with X
    uint8_t CPY(); // Compare with Y
    uint8_t DEC(); // Decrement memory
    uint8_t DEX(); // Decrement X
    uint8_t DEY(); // Decrement Y
    uint8_t EOR(); // Exclusive OR with accumulator
    uint8_t INC(); // Increment memory
    uint8_t INX(); // Increment X
    uint8_t INY(); // Increment Y
    uint8_t JMP(); // Jump
    uint8_t JSR(); // Jump to subroutine
    uint8_t LDA(); // Load accumulator
    uint8_t LDX(); // Load X
    uint8_t LDY(); // Load Y
    uint8_t LSR(); // Logical shift right
    uint8_t NOP(); // No operation
    uint8_t ORA(); // OR with accumulator
    uint8_t PHA(); // Push accumulator
    uint8_t PHP(); // Push processor status
    uint8_t PLA(); // Pull accumulator
    uint8_t PLP(); // Pull processor status
    uint8_t ROL(); // Rotate left
    uint8_t ROR(); // Rotate right
    uint8_t RTI(); // Return from interrupt
    uint8_t RTS(); // Return from subroutine
    uint8_t SBC(); // Subtract with carry
    uint8_t SEC(); // Set carry
    uint8_t SED(); // Set decimal
    uint8_t SEI(); // Set interrupt disable
    uint8_t STA(); // Store accumulator
    uint8_t STX(); // Store X
    uint8_t STY(); // Store Y
    uint8_t TAX(); // Transfer accumulator to X
    uint8_t TAY(); // Transfer accumulator to Y
    uint8_t TSX(); // Transfer stack pointer to X
    uint8_t TXA(); // Transfer X to accumulator
    uint8_t TXS(); // Transfer X to stack pointer
    uint8_t TYA(); // Transfer Y to accumulator
    uint8_t XXX(); // Illegal/undefined opcode (used for unimplemented)
    

private:
    Bus *bus = nullptr;
    uint8_t read(uint16_t address);
    void write(uint16_t address, uint8_t data);

    uint8_t getFlag(cpuFlags flag);
    void setFlag(cpuFlags flag, bool v);

    uint8_t fetchedData = 0x00;
    uint16_t temp = 0x0000;
    uint16_t addr_abs = 0x0000;
    uint16_t addr_rel = 0x0000;
    uint8_t opcode = 0x00;
    uint8_t cycles = 0x00;

    struct Instruction
    {
        std::string name;
        uint8_t(cpu6502::*operateMode)(void) = nullptr;
        uint8_t(cpu6502::*addressingMode)(void) = nullptr;
        uint8_t cycles = 0;
    };

    std::vector<Instruction> lookupTable;
};