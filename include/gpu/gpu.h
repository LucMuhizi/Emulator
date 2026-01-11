#pragma once

#include <cstdint>
#include <vector>
#include <functional>

class Memory;

class GPU {
public:
    GPU(Memory* memory);
    ~GPU();
    
    void Reset();
    void RenderFrame();
    
    void SetFrameBuffer(uint32_t* buffer, int width, int height);
    uint32_t* GetFrameBuffer() const { return frameBuffer; }
    
    // 2D Engine A (Main Screen)
    void RenderEngineA();
    
    // 2D Engine B (Sub Screen)
    void RenderEngineB();
    
    // 3D Engine
    void Render3D();
    
    // Display control
    void SetDisplayMode(int mode);
    
private:
    Memory* memory;
    
    uint32_t* frameBuffer;
    int bufferWidth;
    int bufferHeight;
    
    // Display registers
    struct DisplayRegs {
        uint16_t dispcnt[2];      // Display Control
        uint16_t dispstat[2];     // Display Status
        uint16_t vcount;          // Vertical Count
        uint16_t bgcnt[2][4];     // BG Control
        uint16_t bgofs[2][4][2];  // BG Offset
        uint16_t bghofs[2][4];    // BG Horizontal Offset
        uint16_t bgvofs[2][4];    // BG Vertical Offset
        uint16_t bgpa[2][4];      // BG Rotation/Scaling Parameter A
        uint16_t bgpb[2][4];      // BG Rotation/Scaling Parameter B
        uint16_t bgpc[2][4];      // BG Rotation/Scaling Parameter C
        uint16_t bgpd[2][4];      // BG Rotation/Scaling Parameter D
        uint16_t bgx[2][4];       // BG Reference X
        uint16_t bgy[2][4];       // BG Reference Y
        uint16_t winin[2];        // Window In
        uint16_t winout[2];       // Window Out
        uint16_t mosaic[2];       // Mosaic
        uint16_t bldcnt[2];       // Blend Control
        uint16_t bldalpha[2];     // Blend Alpha
        uint16_t bldy[2];         // Blend Y
    } displayRegs;
    
    // 3D registers
    struct GXRegs {
        uint32_t gxstat;
        uint32_t gxpow;
        uint32_t gxdisp3dcnt;
        uint32_t gxramcnt;
        uint32_t gxtexcnt;
        uint32_t gxteximageparam[4];
        uint32_t gxtexpalettebase[4];
        uint32_t gxclearcolor;
        uint32_t gxclearalpha;
        uint32_t gxcleardepth;
        uint32_t gxfogcolor;
        uint32_t gxfogoffset;
        uint32_t gxfogtable[32];
    } gxRegs;
    
    uint32_t RenderBackground(int engine, int bg, int x, int y);
    uint32_t RenderSprites(int engine, int x, int y);
    void RenderWindow(int engine, int line);
    void ApplyEffects(int engine, int line);
    
    uint32_t BlendPixels(uint32_t pixel1, uint32_t pixel2, int mode);
};

