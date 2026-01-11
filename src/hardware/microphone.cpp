#include "hardware/microphone.h"

Microphone::Microphone() : control(0), sampleRate(8000), enabled(false), bufferPos(0) {
    buffer.resize(1024);
}

Microphone::~Microphone() {
}

void Microphone::Reset() {
    control = 0;
    sampleRate = 8000;
    enabled = false;
    bufferPos = 0;
    buffer.clear();
    buffer.resize(1024);
}

void Microphone::Tick(int cycles) {
    if (!enabled) return;
    
    // Process audio capture
    ProcessAudio();
}

uint16_t Microphone::ReadRegister(uint32_t addr) {
    switch (addr & 0xFF) {
        case 0x00: return control;
        case 0x04: return sampleRate;
        default: return 0;
    }
}

void Microphone::WriteRegister(uint32_t addr, uint16_t value) {
    switch (addr & 0xFF) {
        case 0x00:
            control = value;
            enabled = (value & 0x1) != 0;
            break;
        case 0x04:
            sampleRate = value;
            break;
    }
}

void Microphone::SetInputCallback(std::function<int16_t()> callback) {
    inputCallback = callback;
}

void Microphone::ProcessAudio() {
    if (!inputCallback) return;
    
    // Capture samples at specified rate
    static uint32_t counter = 0;
    counter++;
    
    // Sample rate conversion (simplified)
    uint32_t cyclesPerSample = 33513982 / sampleRate; // NDS clock / sample rate
    if (counter >= cyclesPerSample) {
        counter = 0;
        CaptureSample();
    }
}

void Microphone::CaptureSample() {
    if (bufferPos >= buffer.size()) {
        bufferPos = 0;
    }
    
    int16_t sample = inputCallback ? inputCallback() : 0;
    buffer[bufferPos++] = sample;
}

