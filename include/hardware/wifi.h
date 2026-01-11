#pragma once

#include <cstdint>
#include <vector>
#include <queue>

class WiFi {
public:
    WiFi();
    ~WiFi();
    
    void Reset();
    void Tick(int cycles);
    
    uint16_t ReadRegister(uint32_t addr);
    void WriteRegister(uint32_t addr, uint16_t value);
    
    // Network simulation
    void SendPacket(const std::vector<uint8_t>& data);
    std::vector<uint8_t> ReceivePacket();
    bool HasPacket() const { return !rxQueue.empty(); }
    
private:
    // Registers
    uint16_t regs[256];
    
    // Packet queues
    std::queue<std::vector<uint8_t>> txQueue;
    std::queue<std::vector<uint8_t>> rxQueue;
    
    bool enabled;
    bool connected;
    
    void ProcessTX();
    void ProcessRX();
};

