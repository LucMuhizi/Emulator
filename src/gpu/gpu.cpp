#include "gpu/gpu.h"
#include "memory/memory.h"
#include <cstring>

GPU::GPU(Memory* memory) : memory(memory), frameBuffer(nullptr), bufferWidth(0), bufferHeight(0) {
    Reset();
}

GPU::~GPU() {
}

void GPU::Reset() {
    memset(&displayRegs, 0, sizeof(displayRegs));
    memset(&gxRegs, 0, sizeof(gxRegs));
    
    // Initialize default display settings
    displayRegs.dispcnt[0] = 0x80; // Enable main screen
    displayRegs.dispcnt[1] = 0x80; // Enable sub screen
}

void GPU::SetFrameBuffer(uint32_t* buffer, int width, int height) {
    frameBuffer = buffer;
    bufferWidth = width;
    bufferHeight = height;
}

void GPU::RenderFrame() {
    if (!frameBuffer) return;
    
    // Clear framebuffer
    memset(frameBuffer, 0, bufferWidth * bufferHeight * sizeof(uint32_t));
    
    // Render main screen (Engine A)
    RenderEngineA();
    
    // Render sub screen (Engine B)
    RenderEngineB();
    
    // Render 3D if enabled
    if (displayRegs.dispcnt[0] & 0x08) {
        Render3D();
    }
}

void GPU::RenderEngineA() {
    // Render main screen (256x192)
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            uint32_t pixel = 0xFF000000; // Default: black
            
            // Render backgrounds
            for (int bg = 0; bg < 4; bg++) {
                if (displayRegs.dispcnt[0] & (1 << (8 + bg))) {
                    uint32_t bgPixel = RenderBackground(0, bg, x, y);
                    if (bgPixel != 0) {
                        pixel = bgPixel;
                        break;
                    }
                }
            }
            
            // Render sprites
            uint32_t spritePixel = RenderSprites(0, x, y);
            if (spritePixel != 0) {
                pixel = spritePixel;
            }
            
            // Write to framebuffer (main screen on left)
            if (x < bufferWidth && y < bufferHeight) {
                frameBuffer[y * bufferWidth + x] = pixel;
            }
        }
    }
}

void GPU::RenderEngineB() {
    // Render sub screen (256x192)
    for (int y = 0; y < 192; y++) {
        for (int x = 0; x < 256; x++) {
            uint32_t pixel = 0xFF000000; // Default: black
            
            // Render backgrounds
            for (int bg = 0; bg < 4; bg++) {
                if (displayRegs.dispcnt[1] & (1 << (8 + bg))) {
                    uint32_t bgPixel = RenderBackground(1, bg, x, y);
                    if (bgPixel != 0) {
                        pixel = bgPixel;
                        break;
                    }
                }
            }
            
            // Render sprites
            uint32_t spritePixel = RenderSprites(1, x, y);
            if (spritePixel != 0) {
                pixel = spritePixel;
            }
            
            // Write to framebuffer (sub screen on right)
            int screenX = x + 256;
            if (screenX < bufferWidth && y < bufferHeight) {
                frameBuffer[y * bufferWidth + screenX] = pixel;
            }
        }
    }
}

void GPU::Render3D() {
    // 3D rendering would go here
    // This is a placeholder - full 3D rendering requires OpenGL/DirectX implementation
}

uint32_t GPU::RenderBackground(int engine, int bg, int x, int y) {
    (void)engine; (void)bg; (void)x; (void)y; // Suppress unused parameter warnings
    // Simplified background rendering
    // Full implementation would handle all BG modes, scrolling, rotation, etc.
    
    uint8_t* vram = memory->GetVRAM();
    uint8_t* palette = memory->GetPalette();
    
    // Read BG control register
    uint16_t bgcnt = displayRegs.bgcnt[engine][bg];
    int bgMode = (bgcnt >> 14) & 0x3;
    
    if (bgMode == 0) {
        // Text mode - simplified
        int tileBase = ((bgcnt >> 2) & 0x3) * 0x4000;
        int mapBase = ((bgcnt >> 8) & 0x1F) * 0x800;
        
        int tileX = x / 8;
        int tileY = y / 8;
        int mapIndex = (tileY * 32 + tileX) * 2;
        
        if (mapBase + mapIndex < 0xA4000) {
            uint16_t tileData = vram[mapBase + mapIndex] | (vram[mapBase + mapIndex + 1] << 8);
            int tileNum = tileData & 0x3FF;
            int paletteNum = (tileData >> 12) & 0xF;
            
            // Read tile pixel
            int pixelX = x % 8;
            int pixelY = y % 8;
            int tileAddr = tileBase + tileNum * 32 + pixelY * 4 + (pixelX / 2);
            
            if (tileAddr < 0xA4000) {
                uint8_t pixelData = vram[tileAddr];
                int colorIndex = (pixelX & 1) ? (pixelData >> 4) : (pixelData & 0xF);
                
                if (colorIndex != 0) {
                    int paletteAddr = paletteNum * 32 + colorIndex * 2;
                    if (paletteAddr < 0x400) {
                        uint16_t color = palette[paletteAddr] | (palette[paletteAddr + 1] << 8);
                        uint32_t r = (color & 0x1F) << 3;
                        uint32_t g = ((color >> 5) & 0x1F) << 3;
                        uint32_t b = ((color >> 10) & 0x1F) << 3;
                        return 0xFF000000 | (r << 16) | (g << 8) | b;
                    }
                }
            }
        }
    }
    
    return 0;
}

uint32_t GPU::RenderSprites(int engine, int x, int y) {
    (void)engine; // Suppress unused parameter warning
    
    // Simplified sprite rendering
    uint8_t* oam = memory->GetOAM();
    uint8_t* palette = memory->GetPalette();
    
    // Check sprites in reverse order (priority)
    for (int i = 127; i >= 0; i--) {
        int oamAddr = i * 8;
        uint16_t attr0 = oam[oamAddr] | (oam[oamAddr + 1] << 8);
        uint16_t attr1 = oam[oamAddr + 2] | (oam[oamAddr + 3] << 8);
        uint16_t attr2 = oam[oamAddr + 4] | (oam[oamAddr + 5] << 8);
        
        int spriteY = attr0 & 0xFF;
        int spriteX = attr1 & 0x1FF;
        int tileNum = attr2 & 0x3FF;
        
        if (spriteY == 0 || spriteY >= 192) continue;
        if (spriteX >= 256) continue;
        
        int relY = y - spriteY;
        int relX = x - spriteX;
        if (relY < 0 || relY >= 8) continue;
        if (relX < 0 || relX >= 8) continue;
        
        // Read sprite pixel
        int tileAddr = tileNum * 32 + relY * 4;
        uint8_t pixelData = oam[tileAddr];
        int colorIndex = (relX % 8 < 4) ? (pixelData & 0xF) : (pixelData >> 4);
        
        if (colorIndex != 0) {
            int paletteNum = (attr2 >> 12) & 0xF;
            int paletteAddr = 0x200 + paletteNum * 32 + colorIndex * 2;
            if (paletteAddr < 0x400) {
                uint16_t color = palette[paletteAddr] | (palette[paletteAddr + 1] << 8);
                uint32_t r = (color & 0x1F) << 3;
                uint32_t g = ((color >> 5) & 0x1F) << 3;
                uint32_t b = ((color >> 10) & 0x1F) << 3;
                return 0xFF000000 | (r << 16) | (g << 8) | b;
            }
        }
    }
    
    return 0;
}

void GPU::RenderWindow(int engine, int line) {
    // Window rendering
}

void GPU::ApplyEffects(int engine, int line) {
    // Alpha blending, fade effects, etc.
}

uint32_t GPU::BlendPixels(uint32_t pixel1, uint32_t pixel2, int mode) {
    // Pixel blending
    return pixel1;
}

void GPU::SetDisplayMode(int mode) {
    // Set display mode
}

