#include "memory/memory.h"
#include <fstream>
#include <iostream>
#include <cstring>

Memory::Memory() {
    // Initialize memory regions
    bios9.resize(0x4000);      // 16KB
    bios7.resize(0x4000);      // 16KB
    mainRAM.resize(0x400000);  // 4MB
    sharedWRAM.resize(0x8000); // 32KB
    arm9WRAM.resize(0x10000);  // 64KB
    arm7WRAM.resize(0x4000);   // 16KB
    vram.resize(0xA4000);      // 656KB
    oam.resize(0x800);         // 2KB
    palette.resize(0x400);     // 1KB
    
    memset(&ioRegs, 0, sizeof(ioRegs));
}

Memory::~Memory() {
}

bool Memory::LoadROM(const std::string& path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        return false;
    }
    
    size_t size = file.tellg();
    file.seekg(0, std::ios::beg);
    
    rom.resize(size);
    file.read(reinterpret_cast<char*>(rom.data()), size);
    
    return true;
}

bool Memory::LoadBIOS9(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.read(reinterpret_cast<char*>(bios9.data()), bios9.size());
    return true;
}

bool Memory::LoadBIOS7(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        return false;
    }
    
    file.read(reinterpret_cast<char*>(bios7.data()), bios7.size());
    return true;
}

uint8_t Memory::Read8(uint32_t addr) {
    if (addr >= 0xFFFF0000 && addr < 0xFFFF4000) {
        // ARM9 BIOS
        return bios9[addr - 0xFFFF0000];
    } else if (addr >= 0x00000000 && addr < 0x00004000) {
        // ARM7 BIOS
        return bios7[addr];
    } else if (addr >= 0x02000000 && addr < 0x02400000) {
        // Main RAM
        return mainRAM[addr - 0x02000000];
    } else if (addr >= 0x03000000 && addr < 0x03008000) {
        // Shared WRAM
        return sharedWRAM[addr - 0x03000000];
    } else if (addr >= 0x03008000 && addr < 0x03018000) {
        // ARM9 WRAM
        return arm9WRAM[addr - 0x03008000];
    } else if (addr >= 0x03800000 && addr < 0x03804000) {
        // ARM7 WRAM
        return arm7WRAM[addr - 0x03800000];
    } else if (addr >= 0x06800000 && addr < 0x07240000) {
        // VRAM
        return vram[addr - 0x06800000];
    } else if (addr >= 0x07000000 && addr < 0x07000800) {
        // OAM
        return oam[addr - 0x07000000];
    } else if (addr >= 0x05000000 && addr < 0x05000400) {
        // Palette
        return palette[addr - 0x05000000];
    } else if (addr >= 0x08000000 && addr < 0x0E000000) {
        // Game ROM
        uint32_t romAddr = addr - 0x08000000;
        if (romAddr < rom.size()) {
            return rom[romAddr];
        }
    }
    
    return 0;
}

uint16_t Memory::Read16(uint32_t addr) {
    uint16_t value = Read8(addr);
    value |= (Read8(addr + 1) << 8);
    return value;
}

uint32_t Memory::Read32(uint32_t addr) {
    uint32_t value = Read8(addr);
    value |= (Read8(addr + 1) << 8);
    value |= (Read8(addr + 2) << 16);
    value |= (Read8(addr + 3) << 24);
    return value;
}

void Memory::Write8(uint32_t addr, uint8_t value) {
    if (addr >= 0x02000000 && addr < 0x02400000) {
        mainRAM[addr - 0x02000000] = value;
    } else if (addr >= 0x03000000 && addr < 0x03008000) {
        sharedWRAM[addr - 0x03000000] = value;
    } else if (addr >= 0x03008000 && addr < 0x03018000) {
        arm9WRAM[addr - 0x03008000] = value;
    } else if (addr >= 0x03800000 && addr < 0x03804000) {
        arm7WRAM[addr - 0x03800000] = value;
    } else if (addr >= 0x06800000 && addr < 0x07240000) {
        vram[addr - 0x06800000] = value;
    } else if (addr >= 0x07000000 && addr < 0x07000800) {
        oam[addr - 0x07000000] = value;
    } else if (addr >= 0x05000000 && addr < 0x05000400) {
        palette[addr - 0x05000000] = value;
    }
    // ROM is read-only
}

void Memory::Write16(uint32_t addr, uint16_t value) {
    Write8(addr, value & 0xFF);
    Write8(addr + 1, (value >> 8) & 0xFF);
}

void Memory::Write32(uint32_t addr, uint32_t value) {
    Write8(addr, value & 0xFF);
    Write8(addr + 1, (value >> 8) & 0xFF);
    Write8(addr + 2, (value >> 16) & 0xFF);
    Write8(addr + 3, (value >> 24) & 0xFF);
}

uint32_t Memory::MapAddress(uint32_t addr, bool isARM9) {
    // Address mapping logic
    return addr;
}

bool Memory::IsValidAddress(uint32_t addr, bool isARM9) {
    // Address validation
    return true;
}

