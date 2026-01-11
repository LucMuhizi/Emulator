#pragma once

#include <cstdint>
#include <vector>
#include <string>

class Memory {
public:
    Memory();
    ~Memory();
    
    bool LoadROM(const std::string& path);
    bool LoadBIOS9(const std::string& path);
    bool LoadBIOS7(const std::string& path);
    
    uint8_t Read8(uint32_t addr);
    uint16_t Read16(uint32_t addr);
    uint32_t Read32(uint32_t addr);
    
    void Write8(uint32_t addr, uint8_t value);
    void Write16(uint32_t addr, uint16_t value);
    void Write32(uint32_t addr, uint32_t value);
    
    // Memory regions
    uint8_t* GetMainRAM() { return mainRAM.data(); }
    uint8_t* GetSharedWRAM() { return sharedWRAM.data(); }
    uint8_t* GetARM9WRAM() { return arm9WRAM.data(); }
    uint8_t* GetARM7WRAM() { return arm7WRAM.data(); }
    
    uint8_t* GetVRAM() { return vram.data(); }
    uint8_t* GetOAM() { return oam.data(); }
    uint8_t* GetPalette() { return palette.data(); }
    
private:
    // NDS Memory Map
    std::vector<uint8_t> bios9;      // ARM9 BIOS (16KB)
    std::vector<uint8_t> bios7;      // ARM7 BIOS (16KB)
    std::vector<uint8_t> mainRAM;    // Main RAM (4MB)
    std::vector<uint8_t> sharedWRAM; // Shared WRAM (32KB)
    std::vector<uint8_t> arm9WRAM;   // ARM9 WRAM (64KB)
    std::vector<uint8_t> arm7WRAM;   // ARM7 WRAM (16KB)
    std::vector<uint8_t> vram;       // Video RAM (656KB)
    std::vector<uint8_t> oam;        // OAM (2KB)
    std::vector<uint8_t> palette;    // Palette RAM (1KB)
    
    std::vector<uint8_t> rom;        // Game ROM
    
    // Memory mapping
    uint32_t MapAddress(uint32_t addr, bool isARM9);
    bool IsValidAddress(uint32_t addr, bool isARM9);
    
    // I/O registers (simplified)
    struct IORegisters {
        uint32_t powcnt1;
        uint32_t powcnt2;
        uint32_t exmemcnt;
        uint32_t wramcnt;
        uint32_t vramcnt[9];
        uint32_t vramstat;
    } ioRegs;
};

