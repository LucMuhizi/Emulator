#include "timing/timer.h"

Timer::Timer() : value(0), reload(0), control(0), counter(0), prescaler(0) {
}

Timer::~Timer() {
}

void Timer::Reset() {
    value = 0;
    reload = 0;
    control = 0;
    counter = 0;
    prescaler = 0;
}

void Timer::Tick(int cycles) {
    if (!IsEnabled()) return;
    
    UpdatePrescaler();
    
    counter += cycles;
    if (counter >= prescaler) {
        counter -= prescaler;
        
        if (value == 0) {
            value = reload;
            if (IsIRQEnabled() && callback) {
                callback();
            }
        } else {
            value--;
        }
    }
}

void Timer::SetValue(uint16_t val) {
    value = val;
}

void Timer::SetControl(uint16_t ctrl) {
    control = ctrl;
    UpdatePrescaler();
}

void Timer::SetReload(uint16_t rel) {
    reload = rel;
}

void Timer::SetCallback(std::function<void()> cb) {
    callback = cb;
}

void Timer::UpdatePrescaler() {
    uint32_t prescale = (control >> 0) & 0x3;
    switch (prescale) {
        case 0: prescaler = 1; break;
        case 1: prescaler = 64; break;
        case 2: prescaler = 256; break;
        case 3: prescaler = 1024; break;
    }
}

