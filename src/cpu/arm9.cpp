#include "cpu/arm9.h"
#include "cpu/arm_common.h"
#include "memory/memory.h"
#include <cstring>
#include <algorithm>

// Type alias for 11-bit signed
typedef int16_t int11_t;

ARM9::ARM9(Memory* memory) : memory(memory), thumbMode(false) {
    Reset();
}

ARM9::~ARM9() {
}

void ARM9::Reset() {
    memset(regs, 0, sizeof(regs));
    memset(spsr, 0, sizeof(spsr));
    memset(bankedRegs, 0, sizeof(bankedRegs));
    
    pc = 0xFFFF0000; // ARM9 BIOS entry point
    cpsr = 0x1F;     // System mode, ARM state
    
    thumbMode = false;
}

void ARM9::Execute(int cycles) {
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

void ARM9::ExecuteARM(uint32_t instruction) {
    uint32_t opcode = (instruction >> 24) & 0xFF;
    uint32_t cond = (instruction >> 28) & 0xF;
    
    // Check condition
    if (!CheckCondition(cpsr, cond)) return;
    
    // Decode instruction type
    if ((instruction & 0x0E000000) == 0x0A000000) {
        // Branch instruction (B, BL)
        bool link = (instruction & 0x01000000) != 0;
        int32_t offset = (int32_t)(instruction << 8) >> 6;
        
        if (link) {
            regs[14] = regs[15] - 4; // Save return address
        }
        
        pc = regs[15] + offset;
    } else if ((instruction & 0x0E000000) == 0x04000000) {
        // Data processing
        uint32_t op = (instruction >> 21) & 0xF;
        bool s = (instruction & 0x00100000) != 0;
        uint32_t rn = (instruction >> 16) & 0xF;
        uint32_t rd = (instruction >> 12) & 0xF;
        
        uint32_t op2 = 0;
        uint32_t shiftCarry = 0;
        
        if (instruction & 0x02000000) {
            // Immediate
            op2 = instruction & 0xFF;
            uint32_t rotate = (instruction >> 8) & 0xF;
            op2 = (op2 >> (rotate * 2)) | (op2 << (32 - rotate * 2));
        } else {
            // Register with shift
            uint32_t rm = instruction & 0xF;
            op2 = regs[rm];
            
            bool shiftByReg = (instruction & 0x00000010) != 0;
            if (shiftByReg) {
                uint32_t rs = (instruction >> 8) & 0xF;
                uint32_t shiftAmount = regs[rs] & 0xFF;
                uint32_t shiftType = (instruction >> 5) & 0x3;
                op2 = BarrelShift(op2, shiftType, shiftAmount, shiftCarry);
            } else {
                uint32_t shiftAmount = (instruction >> 7) & 0x1F;
                uint32_t shiftType = (instruction >> 5) & 0x3;
                op2 = BarrelShift(op2, shiftType, shiftAmount, shiftCarry);
            }
        }
        
        uint32_t result = 0;
        switch (op) {
            case 0x0: result = regs[rn] & op2; break; // AND
            case 0x1: result = regs[rn] ^ op2; break; // EOR
            case 0x2: result = regs[rn] - op2; break; // SUB
            case 0x3: result = op2 - regs[rn]; break; // RSB
            case 0x4: result = regs[rn] + op2; break; // ADD
            case 0x5: result = regs[rn] + op2 + ((cpsr >> 29) & 1); break; // ADC
            case 0x6: result = regs[rn] - op2 - (1 - ((cpsr >> 29) & 1)); break; // SBC
            case 0x7: result = op2 - regs[rn] - (1 - ((cpsr >> 29) & 1)); break; // RSC
            case 0x8: result = regs[rn] & op2; break; // TST
            case 0x9: result = regs[rn] ^ op2; break; // TEQ
            case 0xA: result = regs[rn] - op2; break; // CMP
            case 0xB: result = regs[rn] + op2; break; // CMN
            case 0xC: result = regs[rn] | op2; break; // ORR
            case 0xD: result = op2; break; // MOV
            case 0xE: result = regs[rn] & ~op2; break; // BIC
            case 0xF: result = ~op2; break; // MVN
        }
        
        if (rd != 15) {
            regs[rd] = result;
        }
        
        if (s && (rd != 15 || (op >= 0x8 && op <= 0xB))) {
            // Update flags
            bool n = (result & 0x80000000) != 0;
            bool z = (result == 0);
            bool c = shiftCarry;
            bool v = false;
            
            // Calculate carry and overflow for arithmetic operations
            if (op == 0x2 || op == 0x3 || op == 0x6 || op == 0x7 || op == 0xA) {
                // SUB, RSB, SBC, RSC, CMP
                uint32_t a = regs[rn];
                uint32_t b = op2;
                if (op == 0x3 || op == 0x7) std::swap(a, b);
                c = (a >= b);
                v = ((a ^ b) & (a ^ result) & 0x80000000) != 0;
            } else if (op == 0x4 || op == 0x5 || op == 0xB) {
                // ADD, ADC, CMN
                uint64_t sum = (uint64_t)regs[rn] + op2;
                if (op == 0x5) sum += (cpsr >> 29) & 1;
                c = (sum >> 32) != 0;
                v = ((regs[rn] ^ op2 ^ 0x80000000) & (result ^ 0x80000000) & 0x80000000) != 0;
            }
            
            cpsr = (cpsr & ~0xF0000000) | (n ? 0x80000000 : 0) | (z ? 0x40000000 : 0) |
                   (c ? 0x20000000 : 0) | (v ? 0x10000000 : 0);
        }
        
        if (rd == 15 && s) {
            // SPSR to CPSR transfer
            cpsr = spsr[0];
        }
    } else if ((instruction & 0x0C000000) == 0x04000000 && (instruction & 0x02000000) == 0) {
        // Load/Store Multiple (LDM/STM)
        bool l = (instruction & 0x00100000) != 0;
        bool w = (instruction & 0x00200000) != 0;
        bool s = (instruction & 0x00400000) != 0;
        bool u = (instruction & 0x00800000) != 0;
        bool p = (instruction & 0x01000000) != 0;
        uint32_t rn = (instruction >> 16) & 0xF;
        uint16_t regList = instruction & 0xFFFF;
        
        uint32_t addr = regs[rn];
        int regCount = 0;
        for (int i = 0; i < 16; i++) {
            if (regList & (1 << i)) regCount++;
        }
        
        // Calculate base address
        if (!u) addr -= regCount * 4;
        if (p) addr += (u ? 4 : -4);
        
        // Handle register list
        for (int i = 0; i < 16; i++) {
            if (regList & (1 << i)) {
                if (l) {
                    regs[i] = ReadMemory(addr, 4);
                } else {
                    WriteMemory(addr, regs[i], 4);
                }
                addr += 4;
            }
        }
        
        // Writeback
        if (w && !(regList & (1 << rn))) {
            regs[rn] = addr;
        }
        
        if (l && (regList & 0x8000)) {
            // Loading PC - restore CPSR if S bit set
            if (s) {
                cpsr = spsr[0];
            }
        }
        
    } else if ((instruction & 0x0E000000) == 0x08000000) {
        // Load/Store (single)
        bool l = (instruction & 0x00100000) != 0;
        bool b = (instruction & 0x00400000) != 0;
        bool w = (instruction & 0x00200000) != 0;
        bool u = (instruction & 0x00800000) != 0;
        bool p = (instruction & 0x01000000) != 0;
        uint32_t rn = (instruction >> 16) & 0xF;
        uint32_t rd = (instruction >> 12) & 0xF;
        
        uint32_t addr = regs[rn];
        uint32_t offset = 0;
        
        // Calculate offset
        if (instruction & 0x02000000) {
            // Immediate offset
            offset = instruction & 0xFFF;
        } else {
            // Register offset
            uint32_t rm = instruction & 0xF;
            offset = regs[rm];
            
            // Apply shift if specified
            if ((instruction & 0x00000FF0) != 0) {
                uint32_t shiftType = (instruction >> 5) & 0x3;
                uint32_t shiftAmount = (instruction >> 7) & 0x1F;
                uint32_t dummy;
                offset = BarrelShift(offset, shiftType, shiftAmount, dummy);
            }
        }
        
        // Calculate address
        if (p) {
            addr = u ? (addr + offset) : (addr - offset);
        }
        
        // Perform access
        if (l) {
            if (b) {
                regs[rd] = ReadMemory(addr, 1);
            } else {
                regs[rd] = ReadMemory(addr, 4);
            }
        } else {
            if (b) {
                WriteMemory(addr, regs[rd] & 0xFF, 1);
            } else {
                WriteMemory(addr, regs[rd], 4);
            }
        }
        
        // Writeback
        if (!p || w) {
            if (!p) {
                addr = u ? (addr + offset) : (addr - offset);
            }
            if (rn != rd || !l) {
                regs[rn] = addr;
            }
        }
        
    } else if ((instruction & 0x0F000000) == 0x0E000000) {
        // Coprocessor instructions (simplified - mostly NOP)
        // NDS uses coprocessor 15 for system control
        uint32_t cpnum = (instruction >> 8) & 0xF;
        if (cpnum == 15) {
            // System control coprocessor
            uint32_t op1 = (instruction >> 21) & 0x7;
            uint32_t crn = (instruction >> 16) & 0xF;
            uint32_t crm = instruction & 0xF;
            uint32_t op2 = (instruction >> 5) & 0x7;
            uint32_t rd = (instruction >> 12) & 0xF;
            
            bool mcr = (instruction & 0x00100000) == 0;
            if (mcr) {
                // MCR - Move to coprocessor (write)
                // Handle cache/TLB operations
            } else {
                // MRC - Move from coprocessor (read)
                if (crn == 0 && crm == 0) {
                    // Main ID register
                    regs[rd] = 0x41059461; // ARM946E-S
                }
            }
        }
        
    } else if ((instruction & 0x0F000000) == 0x0F000000) {
        // Software interrupt (SWI)
        HandleException(0x13); // Supervisor mode
        
    } else if ((instruction & 0x0E000000) == 0x06000000) {
        // Undefined instruction
        HandleException(0x1B); // Undefined mode
    }
}

void ARM9::ExecuteThumb(uint16_t instruction) {
    uint32_t op = (instruction >> 10) & 0x3F;
    
    if ((instruction & 0xF800) == 0x1800) {
        // ADD/SUB register (format 1)
        bool op = (instruction & 0x0400) != 0;
        uint32_t rd = instruction & 0x7;
        uint32_t rs = (instruction >> 3) & 0x7;
        uint32_t rn = (instruction >> 6) & 0x7;
        
        if (op) {
            regs[rd] = regs[rs] - regs[rn];
        } else {
            regs[rd] = regs[rs] + regs[rn];
        }
        UpdateFlags(regs[rd], regs[rs], regs[rn], op);
        
    } else if ((instruction & 0xF800) == 0x1C00) {
        // ADD/SUB immediate (format 2)
        bool op = (instruction & 0x0400) != 0;
        uint32_t rd = instruction & 0x7;
        uint32_t rs = (instruction >> 3) & 0x7;
        uint32_t imm = (instruction >> 6) & 0x7;
        
        if (op) {
            regs[rd] = regs[rs] - imm;
        } else {
            regs[rd] = regs[rs] + imm;
        }
        UpdateFlags(regs[rd], regs[rs], imm, op);
        
    } else if ((instruction & 0xFF00) == 0x4700) {
        // BX/BLX
        uint32_t rm = (instruction >> 3) & 0xF;
        bool link = (instruction & 0x0080) != 0;
        
        if (link) {
            regs[14] = regs[15] - 2;
        }
        
        uint32_t target = regs[rm];
        thumbMode = (target & 1) != 0;
        pc = target & ~1;
        
    } else if ((instruction & 0xF800) == 0x4800) {
        // LDR PC-relative
        uint32_t rd = (instruction >> 8) & 0x7;
        uint32_t imm = (instruction & 0xFF) << 2;
        uint32_t addr = (regs[15] & ~2) + imm;
        regs[rd] = ReadMemory(addr, 4);
        
    } else if ((instruction & 0xF800) == 0x5000) {
        // STR/STRH/STRB register offset
        bool h = (instruction & 0x0800) != 0;
        bool b = (instruction & 0x0400) != 0;
        uint32_t rd = instruction & 0x7;
        uint32_t rs = (instruction >> 3) & 0x7;
        uint32_t rn = (instruction >> 6) & 0x7;
        
        uint32_t addr = regs[rn] + regs[rs];
        if (b) {
            WriteMemory(addr, regs[rd] & 0xFF, 1);
        } else if (h) {
            WriteMemory(addr, regs[rd] & 0xFFFF, 2);
        } else {
            WriteMemory(addr, regs[rd], 4);
        }
        
    } else if ((instruction & 0xF800) == 0x5800) {
        // LDR/LDRH/LDRB register offset
        bool h = (instruction & 0x0800) != 0;
        bool b = (instruction & 0x0400) != 0;
        uint32_t rd = instruction & 0x7;
        uint32_t rs = (instruction >> 3) & 0x7;
        uint32_t rn = (instruction >> 6) & 0x7;
        
        uint32_t addr = regs[rn] + regs[rs];
        if (b) {
            regs[rd] = ReadMemory(addr, 1);
        } else if (h) {
            regs[rd] = ReadMemory(addr, 2);
        } else {
            regs[rd] = ReadMemory(addr, 4);
        }
        
    } else if ((instruction & 0xF000) == 0xD000) {
        // Conditional branch
        uint32_t cond = (instruction >> 8) & 0xF;
        int8_t offset = instruction & 0xFF;
        
        if (CheckCondition(cpsr, cond)) {
            pc = regs[15] + (offset << 1);
        }
        
    } else if ((instruction & 0xF800) == 0xE000) {
        // Unconditional branch
        int11_t offset = (int16_t)(instruction << 5) >> 4;
        pc = regs[15] + (offset << 1);
        
    } else if ((instruction & 0xFF00) == 0xDF00) {
        // SWI (Software Interrupt)
        HandleException(0x13);
        
    } else if ((instruction & 0xF800) == 0x0000) {
        // LSL/LSR/ASR immediate
        uint32_t op = (instruction >> 11) & 0x3;
        uint32_t rd = instruction & 0x7;
        uint32_t rs = (instruction >> 3) & 0x7;
        uint32_t imm = (instruction >> 6) & 0x1F;
        
        uint32_t dummy;
        regs[rd] = BarrelShift(regs[rs], op, imm, dummy);
        
    } else if ((instruction & 0xF800) == 0x2000) {
        // MOV immediate
        uint32_t rd = (instruction >> 8) & 0x7;
        uint32_t imm = instruction & 0xFF;
        regs[rd] = imm;
        
    } else if ((instruction & 0xF800) == 0x2100) {
        // CMP immediate
        uint32_t rd = (instruction >> 8) & 0x7;
        uint32_t imm = instruction & 0xFF;
        uint32_t result = regs[rd] - imm;
        UpdateFlags(result, regs[rd], imm, true);
        
    } else if ((instruction & 0xF800) == 0x2200) {
        // ADD immediate
        uint32_t rd = (instruction >> 8) & 0x7;
        uint32_t imm = instruction & 0xFF;
        regs[rd] = regs[rd] + imm;
        UpdateFlags(regs[rd], regs[rd] - imm, imm, false);
        
    } else if ((instruction & 0xF800) == 0x2300) {
        // SUB immediate
        uint32_t rd = (instruction >> 8) & 0x7;
        uint32_t imm = instruction & 0xFF;
        regs[rd] = regs[rd] - imm;
        UpdateFlags(regs[rd], regs[rd] + imm, imm, true);
    }
}

uint32_t ARM9::ReadMemory(uint32_t addr, int size) {
    return memory->Read32(addr);
}

void ARM9::WriteMemory(uint32_t addr, uint32_t value, int size) {
    memory->Write32(addr, value);
}

void ARM9::RequestIRQ(int irq) {
    // Handle IRQ
    HandleException(2); // IRQ exception
}

void ARM9::RequestFIQ(int fiq) {
    // Handle FIQ
    HandleException(1); // FIQ exception
}

void ARM9::HandleException(int exceptionType) {
    // Save CPSR to SPSR
    spsr[0] = cpsr;
    
    // Switch to appropriate mode
    SwitchMode(exceptionType == 1 ? 0x11 : 0x12); // FIQ or IRQ mode
    
    // Set PC to exception vector
    uint32_t vector = 0xFFFF0000 + (exceptionType * 4);
    regs[15] = vector;
}

void ARM9::SwitchMode(int newMode) {
    // Save current mode registers
    int oldMode = cpsr & 0x1F;
    if (oldMode != newMode) {
        // Bank registers (simplified)
        cpsr = (cpsr & ~0x1F) | newMode;
    }
}

void ARM9::UpdateFlags(uint32_t result, uint32_t op1, uint32_t op2, bool subtract) {
    bool n = (result & 0x80000000) != 0;
    bool z = (result == 0);
    bool c, v;
    
    if (subtract) {
        c = op1 >= op2;
        v = ((op1 ^ op2) & (op1 ^ result) & 0x80000000) != 0;
    } else {
        uint64_t sum = (uint64_t)op1 + op2;
        c = (sum >> 32) != 0;
        v = ((op1 ^ op2 ^ 0x80000000) & (result ^ 0x80000000) & 0x80000000) != 0;
    }
    
    cpsr = (cpsr & ~0xF0000000) | (n ? 0x80000000 : 0) | (z ? 0x40000000 : 0) |
           (c ? 0x20000000 : 0) | (v ? 0x10000000 : 0);
}

