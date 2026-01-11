#include "input/input.h"
#include "memory/memory.h"

Input::Input(Memory* memory) : memory(memory) {
    Reset();
}

Input::~Input() {
}

void Input::Reset() {
    keyInput = 0x3FF; // All keys released
    extKeyInput = 0x7F;
    touchX = 0;
    touchY = 0;
    UpdateRegisters();
}

void Input::SetKeyState(int key, bool pressed) {
    if (pressed) {
        keyInput &= ~(1 << key);
    } else {
        keyInput |= (1 << key);
    }
    UpdateRegisters();
}

void Input::SetTouch(int x, int y) {
    touchX = x;
    touchY = y;
    UpdateRegisters();
}

void Input::ClearTouch() {
    touchX = 0;
    touchY = 0;
    UpdateRegisters();
}

void Input::UpdateRegisters() {
    // Write to memory-mapped I/O registers
    memory->Write16(0x04000130, keyInput); // KEYINPUT
    memory->Write16(0x04000136, extKeyInput); // EXTKEYIN
    memory->Write16(0x04000138, touchX); // TSC_X
    memory->Write16(0x0400013A, touchY); // TSC_Y
}

