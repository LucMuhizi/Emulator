#include "hardware/rtc.h"
#include <ctime>
#include <chrono>

RTC::RTC() : control(0), status(0), enabled(false) {
    currentTime = time(nullptr);
    lastUpdate = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

RTC::~RTC() {
}

void RTC::Reset() {
    control = 0;
    status = 0;
    enabled = true;
    currentTime = time(nullptr);
    lastUpdate = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

void RTC::Tick(int cycles) {
    if (!enabled) return;
    
    UpdateTime();
}

uint8_t RTC::ReadRegister(uint32_t addr) {
    UpdateTime();
    
    struct tm* timeinfo = localtime(&currentTime);
    
    switch (addr & 0xF) {
        case 0x0: return control;
        case 0x1: return status;
        case 0x2: return timeinfo->tm_sec;
        case 0x3: return timeinfo->tm_min;
        case 0x4: return timeinfo->tm_hour;
        case 0x5: return timeinfo->tm_mday;
        case 0x6: return timeinfo->tm_mon + 1;
        case 0x7: return timeinfo->tm_year % 100;
        case 0x8: return timeinfo->tm_wday;
        default: return 0;
    }
}

void RTC::WriteRegister(uint32_t addr, uint8_t value) {
    switch (addr & 0xF) {
        case 0x0:
            control = value;
            enabled = (value & 0x1) != 0;
            break;
        case 0x1:
            status = value;
            break;
        default:
            // Time registers are read-only in this implementation
            break;
    }
}

void RTC::SetTime(time_t time) {
    currentTime = time;
    lastUpdate = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

time_t RTC::GetTime() const {
    return currentTime;
}

void RTC::UpdateTime() {
    auto now = std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
    
    currentTime += (now - lastUpdate);
    lastUpdate = now;
}

