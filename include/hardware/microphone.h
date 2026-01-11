#pragma once

#include <cstdint>
#include <vector>
#include <functional>

class Microphone {
public:
    Microphone();
    ~Microphone();
    
    void Reset();
    void Tick(int cycles);
    
    uint16_t ReadRegister(uint32_t addr);
    void WriteRegister(uint32_t addr, uint16_t value);
    
    // Audio input
    void SetInputCallback(std::function<int16_t()> callback);
    void ProcessAudio();
    
private:
    uint16_t control;
    uint16_t sampleRate;
    bool enabled;
    
    std::vector<int16_t> buffer;
    uint32_t bufferPos;
    
    std::function<int16_t()> inputCallback;
    
    void CaptureSample();
};

