#pragma once

#include <cstdint>
#include <vector>
#include <array>

class Memory;

class Audio {
public:
    Audio(Memory* memory);
    ~Audio();
    
    void Reset();
    void GenerateSamples(int16_t* buffer, int samples);
    
    void SetSampleRate(int rate) { sampleRate = rate; }
    int GetSampleRate() const { return sampleRate; }
    
private:
    Memory* memory;
    int sampleRate;
    
    // Sound channels
    struct SoundChannel {
        bool enabled;
        uint32_t sampleRate;
        uint32_t timer;
        uint32_t length;
        uint32_t volume;
        int16_t sample;
        std::vector<int16_t> waveData;
    };
    
    std::array<SoundChannel, 16> channels;
    
    // Audio registers
    struct AudioRegs {
        uint16_t soundcnt[2];     // Sound Control
        uint16_t soundbias;       // Sound Bias
        uint32_t sndcapcnt[2];    // Sound Capture Control
        uint32_t fifoa[2];        // FIFO A
        uint32_t fifob[2];        // FIFO B
    } audioRegs;
    
    void UpdateChannel(int channel);
    int16_t MixSamples();
};

