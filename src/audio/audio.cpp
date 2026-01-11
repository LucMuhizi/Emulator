#include "audio/audio.h"
#include "memory/memory.h"
#include <cstring>

Audio::Audio(Memory* memory) : memory(memory), sampleRate(44100) {
    Reset();
}

Audio::~Audio() {
}

void Audio::Reset() {
    memset(&audioRegs, 0, sizeof(audioRegs));
    
    for (auto& channel : channels) {
        channel.enabled = false;
        channel.sampleRate = 0;
        channel.timer = 0;
        channel.length = 0;
        channel.volume = 0;
        channel.sample = 0;
        channel.waveData.clear();
    }
}

void Audio::GenerateSamples(int16_t* buffer, int samples) {
    for (int i = 0; i < samples; i++) {
        int16_t sample = MixSamples();
        buffer[i * 2] = sample;     // Left channel
        buffer[i * 2 + 1] = sample; // Right channel
    }
}

int16_t Audio::MixSamples() {
    int32_t mixed = 0;
    int activeChannels = 0;
    
    for (int i = 0; i < 16; i++) {
        if (channels[i].enabled) {
            UpdateChannel(i);
            mixed += channels[i].sample * channels[i].volume / 127;
            activeChannels++;
        }
    }
    
    if (activeChannels > 0) {
        mixed /= activeChannels;
    }
    
    // Clamp to 16-bit range
    if (mixed > 32767) mixed = 32767;
    if (mixed < -32768) mixed = -32768;
    
    return (int16_t)mixed;
}

void Audio::UpdateChannel(int channel) {
    auto& ch = channels[channel];
    
    if (!ch.enabled) return;
    
    // Update timer
    ch.timer++;
    if (ch.timer >= ch.sampleRate) {
        ch.timer = 0;
        
        // Generate sample (simplified - would read from wave data)
        ch.sample = 0;
    }
}

