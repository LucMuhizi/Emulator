#pragma once

#include <cstdint>
#include <functional>

class Timer {
public:
    Timer();
    ~Timer();
    
    void Reset();
    void Tick(int cycles);
    
    void SetValue(uint16_t value);
    uint16_t GetValue() const { return value; }
    
    void SetControl(uint16_t control);
    uint16_t GetControl() const { return control; }
    
    void SetReload(uint16_t reload);
    uint16_t GetReload() const { return reload; }
    
    void SetCallback(std::function<void()> callback);
    
    bool IsEnabled() const { return (control & 0x80) != 0; }
    bool IsIRQEnabled() const { return (control & 0x40) != 0; }
    
private:
    uint16_t value;
    uint16_t reload;
    uint16_t control;
    uint32_t counter;
    uint32_t prescaler;
    
    std::function<void()> callback;
    
    void UpdatePrescaler();
};

