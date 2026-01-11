#pragma once

#include <cstdint>
#include <memory>

class Memory;

class ARM9 {
public:
    ARM9(Memory* memory);
    ~ARM9();
    
    void Reset();
    void Execute(int cycles);
    
    uint32_t GetPC() const { return pc; }
    uint32_t GetReg(int index) const { return regs[index]; }
    void SetReg(int index, uint32_t value) { regs[index] = value; }
    
    uint32_t GetCPSR() const { return cpsr; }
    
    // Interrupt handling
    void RequestIRQ(int irq);
    void RequestFIQ(int fiq);
    
private:
    Memory* memory;
    
    uint32_t regs[16];  // R0-R15
    uint32_t pc;        // Program Counter
    uint32_t cpsr;      // Current Program Status Register
    
    uint32_t spsr[5];   // Saved Program Status Registers (for each mode)
    uint32_t bankedRegs[7][7]; // Banked registers for different modes
    
    bool thumbMode;
    
    void ExecuteARM(uint32_t instruction);
    void ExecuteThumb(uint16_t instruction);
    
    uint32_t ReadMemory(uint32_t addr, int size);
    void WriteMemory(uint32_t addr, uint32_t value, int size);
    
    void HandleException(int exceptionType);
    void SwitchMode(int newMode);
    void UpdateFlags(uint32_t result, uint32_t op1, uint32_t op2, bool subtract);
};

