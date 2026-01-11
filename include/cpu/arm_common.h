#pragma once

#include <cstdint>

// ARM condition codes
enum ARMCondition {
    COND_EQ = 0x0, // Equal
    COND_NE = 0x1, // Not equal
    COND_CS = 0x2, // Carry set
    COND_CC = 0x3, // Carry clear
    COND_MI = 0x4, // Minus/negative
    COND_PL = 0x5, // Plus/positive
    COND_VS = 0x6, // Overflow
    COND_VC = 0x7, // No overflow
    COND_HI = 0x8, // Unsigned higher
    COND_LS = 0x9, // Unsigned lower or same
    COND_GE = 0xA, // Signed greater or equal
    COND_LT = 0xB, // Signed less than
    COND_GT = 0xC, // Signed greater than
    COND_LE = 0xD, // Signed less than or equal
    COND_AL = 0xE, // Always
    COND_NV = 0xF  // Never
};

// ARM processor modes
enum ARMMode {
    MODE_USR = 0x10,
    MODE_FIQ = 0x11,
    MODE_IRQ = 0x12,
    MODE_SVC = 0x13,
    MODE_ABT = 0x17,
    MODE_UND = 0x1B,
    MODE_SYS = 0x1F
};

// Helper functions for condition checking
inline bool CheckCondition(uint32_t cpsr, uint32_t cond) {
    bool n = (cpsr & 0x80000000) != 0;
    bool z = (cpsr & 0x40000000) != 0;
    bool c = (cpsr & 0x20000000) != 0;
    bool v = (cpsr & 0x10000000) != 0;
    
    switch (cond) {
        case COND_EQ: return z;
        case COND_NE: return !z;
        case COND_CS: return c;
        case COND_CC: return !c;
        case COND_MI: return n;
        case COND_PL: return !n;
        case COND_VS: return v;
        case COND_VC: return !v;
        case COND_HI: return c && !z;
        case COND_LS: return !c || z;
        case COND_GE: return n == v;
        case COND_LT: return n != v;
        case COND_GT: return !z && (n == v);
        case COND_LE: return z || (n != v);
        case COND_AL: return true;
        case COND_NV: return false;
        default: return true;
    }
}

// Barrel shifter operations
inline uint32_t BarrelShift(uint32_t value, uint32_t type, uint32_t amount, uint32_t& carry) {
    if (amount == 0) {
        carry = (value & 0x80000000) ? 1 : 0;
        return value;
    }
    
    switch (type) {
        case 0: // LSL (Logical Shift Left)
            if (amount >= 32) {
                carry = 0;
                return 0;
            }
            carry = (value >> (32 - amount)) & 1;
            return value << amount;
            
        case 1: // LSR (Logical Shift Right)
            if (amount >= 32) {
                carry = 0;
                return 0;
            }
            carry = (value >> (amount - 1)) & 1;
            return value >> amount;
            
        case 2: // ASR (Arithmetic Shift Right)
            if (amount >= 32) {
                carry = (value & 0x80000000) ? 1 : 0;
                return (int32_t)value >> 31;
            }
            carry = (value >> (amount - 1)) & 1;
            return (int32_t)value >> amount;
            
        case 3: // ROR (Rotate Right)
            amount &= 31;
            if (amount == 0) {
                carry = (value & 0x80000000) ? 1 : 0;
                return value;
            }
            carry = (value >> (amount - 1)) & 1;
            return (value >> amount) | (value << (32 - amount));
            
        default:
            return value;
    }
}

