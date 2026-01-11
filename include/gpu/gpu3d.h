#pragma once

#include <cstdint>
#include <vector>
#include <array>
#include <GL/gl.h>

struct Vertex {
    float x, y, z, w;
    float nx, ny, nz;
    float u, v;
    uint32_t color;
};

struct Polygon {
    uint32_t vertices[4]; // Up to 4 vertices (quads)
    uint32_t vertexCount;
    uint32_t textureID;
    uint32_t paletteID;
    bool transparent;
    uint32_t alpha;
    uint32_t polygonID;
    uint32_t depth;
};

class GPU3D {
public:
    GPU3D();
    ~GPU3D();
    
    void Reset();
    void Render();
    
    // Command processing
    void ProcessCommand(uint32_t command);
    void ProcessVertexList(const std::vector<Vertex>& vertices);
    
    // Matrix operations
    void LoadMatrix(uint32_t matrix, const float* data);
    void MultMatrix(uint32_t matrix, const float* data);
    
    // Viewport and projection
    void SetViewport(int x, int y, int width, int height);
    void SetProjection(float fov, float near, float far);
    
    // Texture management
    void LoadTexture(uint32_t id, const uint8_t* data, int width, int height, int format);
    void LoadPalette(uint32_t id, const uint16_t* data, int size);
    
    // Clear operations
    void ClearColor(uint32_t color);
    void ClearDepth(uint32_t depth);
    void ClearStencil(uint8_t stencil);
    
    // Get framebuffer
    uint32_t* GetFrameBuffer() { return frameBuffer.data(); }
    
private:
    // OpenGL state
    GLuint framebuffer;
    GLuint colorTexture;
    GLuint depthTexture;
    GLuint shaderProgram;
    
    // Matrices
    float projectionMatrix[16];
    float modelViewMatrix[16];
    float textureMatrix[16];
    std::array<float[16], 32> matrixStack;
    int matrixStackPointer;
    
    // Geometry
    std::vector<Vertex> vertices;
    std::vector<Polygon> polygons;
    
    // Textures
    std::array<GLuint, 256> textures;
    std::array<uint16_t, 256 * 256> palettes;
    
    // Rendering state
    uint32_t clearColor;
    uint32_t clearDepth;
    uint8_t clearStencil;
    
    int viewportX, viewportY, viewportWidth, viewportHeight;
    float projectionFOV, projectionNear, projectionFar;
    
    // Framebuffer
    std::vector<uint32_t> frameBuffer;
    std::vector<float> depthBuffer;
    int bufferWidth, bufferHeight;
    
    // Vertex processing
    void TransformVertex(Vertex& v);
    void ClipPolygon(Polygon& poly);
    void RasterizePolygon(const Polygon& poly);
    uint32_t BlendPixels(uint32_t dst, uint32_t src, uint32_t alpha);
    
    // Shader compilation
    void CompileShaders();
    
    // Matrix math
    void MatrixMultiply(float* result, const float* a, const float* b);
    void MatrixIdentity(float* m);
    void MatrixPerspective(float* m, float fov, float aspect, float near, float far);
};

