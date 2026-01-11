#pragma once

#include <cstdint>
#include <ctime>

class RTC {
public:
    RTC();
    ~RTC();
    
    void Reset();
    void Tick(int cycles);
    
    uint8_t ReadRegister(uint32_t addr);
    void WriteRegister(uint32_t addr, uint8_t value);
    
    void SetTime(time_t time);
    time_t GetTime() const;
    
private:
    uint8_t control;
    uint8_t status;
    bool enabled;
    
    time_t currentTime;
    time_t lastUpdate;
    
    void UpdateTime();
};

