#pragma once

#include <string>
#include <memory>
#include <atomic>
#include <thread>
#include <functional>
#include "cpu/arm9.h"
#include "cpu/arm7.h"
#include "memory/memory.h"
#include "gpu/gpu.h"
#include "gpu/gpu3d.h"
#include "audio/audio.h"
#include "input/input.h"
#include "timing/timer.h"
#include "memory/dma.h"
#include "hardware/wifi.h"
#include "hardware/microphone.h"
#include "hardware/rtc.h"

class Emulator {
public:
    Emulator();
    ~Emulator();

    bool LoadROM(const std::string& romPath);
    bool LoadBIOS(const std::string& arm9BiosPath, const std::string& arm7BiosPath);
    
    void Run();
    void Stop();
    void Reset();
    
    void SetFrameLimit(bool enabled) { frameLimitEnabled = enabled; }
    void SetSpeed(int percent) { speedPercent = percent; }
    
    bool IsRunning() const { return running; }
    
    // Graphics callbacks
    void SetFrameCallback(std::function<void(uint32_t*, int, int)> callback);
    void SetFrameBuffer(uint32_t* buffer, int width, int height);
    
    // Input callbacks
    void OnKeyDown(int key);
    void OnKeyUp(int key);
    void OnTouch(int x, int y);
    void OnTouchRelease();

private:
    void EmulationThread();
    void ExecuteFrame();
    
    std::unique_ptr<ARM9> arm9;
    std::unique_ptr<ARM7> arm7;
    std::unique_ptr<Memory> memory;
    std::unique_ptr<GPU> gpu;
    std::unique_ptr<GPU3D> gpu3d;
    std::unique_ptr<Audio> audio;
    std::unique_ptr<Input> input;
    
    std::array<std::unique_ptr<Timer>, 8> timers;
    std::array<std::unique_ptr<DMA>, 4> dmaChannels;
    std::unique_ptr<WiFi> wifi;
    std::unique_ptr<Microphone> microphone;
    std::unique_ptr<RTC> rtc;
    
    std::atomic<bool> running;
    std::thread emulationThread;
    
    bool frameLimitEnabled;
    int speedPercent;
    
    std::function<void(uint32_t*, int, int)> frameCallback;
    
    uint64_t frameCount;
    uint64_t lastTime;
};

