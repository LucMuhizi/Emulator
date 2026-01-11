#include "cpu/arm7.h"
#include "memory/memory.h"
#include <cstring>

ARM7::ARM7(Memory* memory) : memory(memory), thumbMode(false) {
    Reset();
}

ARM7::~ARM7() {
}

void ARM7::Reset() {
    memset(regs, 0, sizeof(regs));
    memset(spsr, 0, sizeof(spsr));
    memset(bankedRegs, 0, sizeof(bankedRegs));
    
    pc = 0x00000000; // ARM7 BIOS entry point
    cpsr = 0x1F;     // System mode, ARM state
    
    thumbMode = false;
}

void ARM7::Execute(int cycles) {
    for (int i = 0; i < cycles; i++) {
        if (thumbMode) {
            uint16_t instruction = ReadMemory(pc, 2);
            ExecuteThumb(instruction);
            pc += 2;
        } else {
            uint32_t instruction = ReadMemory(pc, 4);
            ExecuteARM(instruction);
            pc += 4;
        }
    }
}

void ARM7::ExecuteARM(uint32_t instruction) {
    // Same as ARM9 implementation
    uint32_t opcode = (instruction >> 24) & 0xFF;
    uint32_t cond = (instruction >> 28) & 0xF;
    
    bool execute = true;
    switch (cond) {
        case 0x0: execute = (cpsr & 0x20000000) != 0; break;
        case 0x1: execute = (cpsr & 0x20000000) == 0; break;
        case 0xE: execute = true; break;
        default: execute = true; break;
    }
    
    if (!execute) return;
    
    if ((instruction & 0x0E000000) == 0x0A000000) {
        int32_t offset = (int32_t)(instruction << 8) >> 6;
        pc = regs[15] + offset;
    } else if ((instruction & 0x0E000000) == 0x04000000) {
        uint32_t op = (instruction >> 21) & 0xF;
        uint32_t rn = (instruction >> 16) & 0xF;
        uint32_t rd = (instruction >> 12) & 0xF;
        
        uint32_t op2 = instruction & 0xFF;
        uint32_t result = 0;
        
        switch (op) {
            case 0x0: result = regs[rn] & op2; break;
            case 0x2: result = regs[rn] - op2; break;
            case 0x4: result = regs[rn] + op2; break;
            case 0xD: result = op2; break;
            default: result = regs[rn]; break;
        }
        
        if (rd != 15) {
            regs[rd] = result;
        }
    }
}

void ARM7::ExecuteThumb(uint16_t instruction) {
    uint32_t op = (instruction >> 11) & 0x1F;
    
    switch (op) {
        case 0x1C: case 0x1D: {
            bool op = (instruction & 0x0400) != 0;
            uint32_t rd = instruction & 0x7;
            uint32_t rs = (instruction >> 3) & 0x7;
            uint32_t imm = (instruction >> 6) & 0x7;
            
            if (op) {
                regs[rd] = regs[rs] - imm;
            } else {
                regs[rd] = regs[rs] + imm;
            }
            break;
        }
        default:
            break;
    }
}

uint32_t ARM7::ReadMemory(uint32_t addr, int size) {
    return memory->Read32(addr);
}

void ARM7::WriteMemory(uint32_t addr, uint32_t value, int size) {
    memory->Write32(addr, value);
}

void ARM7::RequestIRQ(int irq) {
    HandleException(2);
}

void ARM7::RequestFIQ(int fiq) {
    HandleException(1);
}

void ARM7::HandleException(int exceptionType) {
    spsr[0] = cpsr;
    SwitchMode(exceptionType == 1 ? 0x11 : 0x12);
    uint32_t vector = 0x00000000 + (exceptionType * 4);
    regs[15] = vector;
}

void ARM7::SwitchMode(int newMode) {
    int oldMode = cpsr & 0x1F;
    if (oldMode != newMode) {
        cpsr = (cpsr & ~0x1F) | newMode;
    }
}

