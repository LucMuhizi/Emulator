#include "hardware/wifi.h"
#include <cstring>

WiFi::WiFi() : enabled(false), connected(false) {
    memset(regs, 0, sizeof(regs));
}

WiFi::~WiFi() {
}

void WiFi::Reset() {
    memset(regs, 0, sizeof(regs));
    while (!txQueue.empty()) txQueue.pop();
    while (!rxQueue.empty()) rxQueue.pop();
    enabled = false;
    connected = false;
}

void WiFi::Tick(int cycles) {
    if (!enabled) return;
    
    ProcessTX();
    ProcessRX();
}

uint16_t WiFi::ReadRegister(uint32_t addr) {
    uint32_t index = (addr & 0xFF) / 2;
    if (index < 256) {
        return regs[index];
    }
    return 0;
}

void WiFi::WriteRegister(uint32_t addr, uint16_t value) {
    uint32_t index = (addr & 0xFF) / 2;
    if (index < 256) {
        regs[index] = value;
        
        // Handle register writes
        if (index == 0) {
            // Control register
            enabled = (value & 0x1) != 0;
        }
    }
}

void WiFi::SendPacket(const std::vector<uint8_t>& data) {
    if (enabled && connected) {
        txQueue.push(data);
    }
}

std::vector<uint8_t> WiFi::ReceivePacket() {
    if (rxQueue.empty()) {
        return std::vector<uint8_t>();
    }
    
    std::vector<uint8_t> packet = rxQueue.front();
    rxQueue.pop();
    return packet;
}

void WiFi::ProcessTX() {
    // Process transmit queue
    // In a full implementation, would send packets over network
}

void WiFi::ProcessRX() {
    // Process receive queue
    // In a full implementation, would receive packets from network
}

