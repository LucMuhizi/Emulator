#include "memory/dma.h"
#include "memory/memory.h"

DMA::DMA(Memory* memory, int channel) 
    : memory(memory), channel(channel), source(0), dest(0), count(0), control(0),
      active(false), currentSource(0), currentDest(0), remaining(0) {
}

DMA::~DMA() {
}

void DMA::Reset() {
    source = 0;
    dest = 0;
    count = 0;
    control = 0;
    active = false;
    currentSource = 0;
    currentDest = 0;
    remaining = 0;
}

void DMA::Tick(int cycles) {
    if (!active || !IsEnabled()) return;
    
    // Perform transfer
    for (int i = 0; i < cycles && remaining > 0; i++) {
        DoTransfer();
        remaining--;
        
        if (remaining == 0) {
            active = false;
            if (control & 0x4000) {
                // Repeat
                remaining = count;
                currentSource = source;
                currentDest = dest;
            }
            break;
        }
    }
}

void DMA::SetSource(uint32_t addr) {
    source = addr;
    currentSource = addr;
}

void DMA::SetDest(uint32_t addr) {
    dest = addr;
    currentDest = addr;
}

void DMA::SetCount(uint16_t cnt) {
    count = cnt;
    remaining = cnt;
}

void DMA::SetControl(uint16_t ctrl) {
    bool wasEnabled = IsEnabled();
    control = ctrl;
    
    if (IsEnabled() && !wasEnabled) {
        StartTransfer();
    }
}

void DMA::StartTransfer() {
    active = true;
    currentSource = source;
    currentDest = dest;
    remaining = count;
}

void DMA::DoTransfer() {
    uint32_t transferSize = (control & 0x0400) ? 4 : 2;
    
    if (transferSize == 4) {
        uint32_t value = memory->Read32(currentSource);
        memory->Write32(currentDest, value);
    } else {
        uint16_t value = memory->Read16(currentSource);
        memory->Write16(currentDest, value);
    }
    
    UpdateAddresses();
}

void DMA::UpdateAddresses() {
    int srcMode = (control >> 7) & 0x3;
    int dstMode = (control >> 5) & 0x3;
    uint32_t transferSize = (control & 0x0400) ? 4 : 2;
    
    // Update source address
    switch (srcMode) {
        case 0: // Increment
            currentSource += transferSize;
            break;
        case 1: // Decrement
            currentSource -= transferSize;
            break;
        case 2: // Fixed
            // No change
            break;
        case 3: // Increment/reload
            currentSource += transferSize;
            break;
    }
    
    // Update dest address
    switch (dstMode) {
        case 0: // Increment
            currentDest += transferSize;
            break;
        case 1: // Decrement
            currentDest -= transferSize;
            break;
        case 2: // Fixed
            // No change
            break;
        case 3: // Increment/reload
            currentDest += transferSize;
            break;
    }
}

