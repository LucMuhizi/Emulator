#pragma once

#include <cstdint>

class Memory;

class Input {
public:
    Input(Memory* memory);
    ~Input();
    
    void Reset();
    
    void SetKeyState(int key, bool pressed);
    void SetTouch(int x, int y);
    void ClearTouch();
    
    enum Key {
        KEY_A = 0,
        KEY_B = 1,
        KEY_SELECT = 2,
        KEY_START = 3,
        KEY_RIGHT = 4,
        KEY_LEFT = 5,
        KEY_UP = 6,
        KEY_DOWN = 7,
        KEY_R = 8,
        KEY_L = 9,
        KEY_X = 10,
        KEY_Y = 11
    };
    
private:
    Memory* memory;
    
    uint16_t keyInput;
    uint16_t extKeyInput;
    uint16_t touchX;
    uint16_t touchY;
    
    void UpdateRegisters();
};

