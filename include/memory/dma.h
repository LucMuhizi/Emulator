#pragma once

#include <cstdint>

class Memory;

class DMA {
public:
    DMA(Memory* memory, int channel);
    ~DMA();
    
    void Reset();
    void Tick(int cycles);
    
    void SetSource(uint32_t addr);
    void SetDest(uint32_t addr);
    void SetCount(uint16_t count);
    void SetControl(uint16_t control);
    
    uint32_t GetSource() const { return source; }
    uint32_t GetDest() const { return dest; }
    uint16_t GetCount() const { return count; }
    uint16_t GetControl() const { return control; }
    
    bool IsEnabled() const { return (control & 0x8000) != 0; }
    bool IsActive() const { return active; }
    
private:
    Memory* memory;
    int channel;
    
    uint32_t source;
    uint32_t dest;
    uint16_t count;
    uint16_t control;
    
    bool active;
    uint32_t currentSource;
    uint32_t currentDest;
    uint16_t remaining;
    
    void StartTransfer();
    void DoTransfer();
    void UpdateAddresses();
};

