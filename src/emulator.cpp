#include "emulator.h"
#include "memory/memory.h"
#include <iostream>
#include <fstream>
#include <chrono>
#include <thread>
#include <cstring>
#include <array>
#include <algorithm>

Emulator::Emulator() 
    : frameLimitEnabled(true), speedPercent(100), frameCount(0), lastTime(0) {
    memory = std::make_unique<Memory>();
    arm9 = std::make_unique<ARM9>(memory.get());
    arm7 = std::make_unique<ARM7>(memory.get());
    gpu = std::make_unique<GPU>(memory.get());
    gpu3d = std::make_unique<GPU3D>();
    audio = std::make_unique<Audio>(memory.get());
    input = std::make_unique<Input>(memory.get());
    
    // Initialize timers
    for (int i = 0; i < 8; i++) {
        timers[i] = std::make_unique<Timer>();
    }
    
    // Initialize DMA channels
    for (int i = 0; i < 4; i++) {
        dmaChannels[i] = std::make_unique<DMA>(memory.get(), i);
    }
    
    wifi = std::make_unique<WiFi>();
    microphone = std::make_unique<Microphone>();
    rtc = std::make_unique<RTC>();
    
    running = false;
}

Emulator::~Emulator() {
    Stop();
}

bool Emulator::LoadROM(const std::string& romPath) {
    if (!memory->LoadROM(romPath)) {
        std::cerr << "Failed to load ROM: " << romPath << std::endl;
        return false;
    }
    
    Reset();
    return true;
}

bool Emulator::LoadBIOS(const std::string& arm9BiosPath, const std::string& arm7BiosPath) {
    if (!memory->LoadBIOS9(arm9BiosPath)) {
        std::cerr << "Failed to load ARM9 BIOS: " << arm9BiosPath << std::endl;
        return false;
    }
    
    if (!memory->LoadBIOS7(arm7BiosPath)) {
        std::cerr << "Failed to load ARM7 BIOS: " << arm7BiosPath << std::endl;
        return false;
    }
    
    return true;
}

void Emulator::Run() {
    if (running) return;
    
    running = true;
    emulationThread = std::thread(&Emulator::EmulationThread, this);
}

void Emulator::Stop() {
    if (!running) return;
    
    running = false;
    if (emulationThread.joinable()) {
        emulationThread.join();
    }
}

void Emulator::Reset() {
    arm9->Reset();
    arm7->Reset();
    gpu->Reset();
    gpu3d->Reset();
    audio->Reset();
    input->Reset();
    
    for (auto& timer : timers) {
        timer->Reset();
    }
    
    for (auto& dma : dmaChannels) {
        dma->Reset();
    }
    
    wifi->Reset();
    microphone->Reset();
    rtc->Reset();
    
    frameCount = 0;
    lastTime = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

void Emulator::SetFrameCallback(std::function<void(uint32_t*, int, int)> callback) {
    frameCallback = callback;
}

void Emulator::SetFrameBuffer(uint32_t* buffer, int width, int height) {
    gpu->SetFrameBuffer(buffer, width, height);
}

void Emulator::OnKeyDown(int key) {
    input->SetKeyState(key, true);
}

void Emulator::OnKeyUp(int key) {
    input->SetKeyState(key, false);
}

void Emulator::OnTouch(int x, int y) {
    input->SetTouch(x, y);
}

void Emulator::OnTouchRelease() {
    input->ClearTouch();
}

void Emulator::EmulationThread() {
    const int targetFPS = 60;
    const double frameTime = 1000.0 / targetFPS;
    
    while (running) {
        auto startTime = std::chrono::steady_clock::now();
        
        ExecuteFrame();
        
        if (frameLimitEnabled) {
            auto endTime = std::chrono::steady_clock::now();
            auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(
                endTime - startTime).count();
            
            int targetTime = (int)(frameTime * 100 / speedPercent);
            if (elapsed < targetTime) {
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(targetTime - elapsed));
            }
        }
    }
}

void Emulator::ExecuteFrame() {
    // Execute ARM9 and ARM7 CPUs
    // NDS runs at ~33.5 MHz, so we need to execute ~559,000 cycles per frame (60 FPS)
    const int cyclesPerFrame = 559000;
    const int stepSize = 100;
    
    for (int i = 0; i < cyclesPerFrame; i += stepSize) {
        // Execute CPUs
        arm9->Execute(stepSize);
        arm7->Execute(stepSize);
        
        // Update timers
        for (auto& timer : timers) {
            timer->Tick(stepSize);
        }
        
        // Update DMA
        for (auto& dma : dmaChannels) {
            dma->Tick(stepSize);
        }
        
        // Update hardware
        wifi->Tick(stepSize);
        microphone->Tick(stepSize);
        rtc->Tick(stepSize);
    }
    
    // Render 2D frame
    gpu->RenderFrame();
    
    // Render 3D frame
    gpu3d->Render();
    
    // Blend 3D onto 2D (simplified - would need proper compositing)
    uint32_t* gpuBuffer = gpu->GetFrameBuffer();
    uint32_t* gpu3dBuffer = gpu3d->GetFrameBuffer();
    if (gpuBuffer && gpu3dBuffer) {
        for (int i = 0; i < 256 * 192; i++) {
            // Simple alpha blending
            uint32_t pixel3d = gpu3dBuffer[i];
            if ((pixel3d & 0xFF000000) != 0) {
                gpuBuffer[i] = pixel3d;
            }
        }
    }
    
    // Call frame callback if set
    if (frameCallback && gpu->GetFrameBuffer()) {
        frameCallback(gpu->GetFrameBuffer(), 256 * 2, 192);
    }
    
    // Generate audio samples
    int16_t audioBuffer[735 * 2]; // ~735 samples per frame at 44100 Hz
    audio->GenerateSamples(audioBuffer, 735);
    
    frameCount++;
}

