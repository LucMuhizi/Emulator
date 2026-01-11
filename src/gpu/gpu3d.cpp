#include "gpu/gpu3d.h"
#include <cmath>
#include <cstring>
#include <algorithm>

#ifdef _WIN32
#include <windows.h>
#endif
#include <GL/gl.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

GPU3D::GPU3D() : bufferWidth(256), bufferHeight(192) {
    frameBuffer.resize(bufferWidth * bufferHeight);
    depthBuffer.resize(bufferWidth * bufferHeight);
    Reset();
}

GPU3D::~GPU3D() {
    if (framebuffer) {
        glDeleteFramebuffers(1, &framebuffer);
    }
    if (colorTexture) {
        glDeleteTextures(1, &colorTexture);
    }
    if (depthTexture) {
        glDeleteTextures(1, &depthTexture);
    }
}

void GPU3D::Reset() {
    memset(projectionMatrix, 0, sizeof(projectionMatrix));
    memset(modelViewMatrix, 0, sizeof(modelViewMatrix));
    memset(textureMatrix, 0, sizeof(textureMatrix));
    
    MatrixIdentity(projectionMatrix);
    MatrixIdentity(modelViewMatrix);
    MatrixIdentity(textureMatrix);
    
    for (auto& m : matrixStack) {
        MatrixIdentity(m);
    }
    matrixStackPointer = 0;
    
    vertices.clear();
    polygons.clear();
    
    clearColor = 0;
    clearDepth = 0x7FFF;
    clearStencil = 0;
    
    viewportX = 0;
    viewportY = 0;
    viewportWidth = 256;
    viewportHeight = 192;
    
    projectionFOV = 60.0f;
    projectionNear = 0.1f;
    projectionFar = 1000.0f;
    
    std::fill(frameBuffer.begin(), frameBuffer.end(), clearColor);
    std::fill(depthBuffer.begin(), depthBuffer.end(), 1.0f);
    
    CompileShaders();
}

void GPU3D::CompileShaders() {
    // Simple shader source (would use proper GLSL in full implementation)
    const char* vertexShader = R"(
        #version 120
        attribute vec3 position;
        attribute vec3 normal;
        attribute vec2 texCoord;
        attribute vec4 color;
        
        uniform mat4 projection;
        uniform mat4 modelView;
        uniform mat4 textureMatrix;
        
        varying vec2 vTexCoord;
        varying vec4 vColor;
        
        void main() {
            gl_Position = projection * modelView * vec4(position, 1.0);
            vTexCoord = (textureMatrix * vec4(texCoord, 0.0, 1.0)).xy;
            vColor = color;
        }
    )";
    
    const char* fragmentShader = R"(
        #version 120
        uniform sampler2D texture;
        uniform bool useTexture;
        
        varying vec2 vTexCoord;
        varying vec4 vColor;
        
        void main() {
            if (useTexture) {
                gl_FragColor = texture2D(texture, vTexCoord) * vColor;
            } else {
                gl_FragColor = vColor;
            }
        }
    )";
    
    // Compile shaders (simplified - would use proper OpenGL calls)
    // In a full implementation, use glCreateShader, glShaderSource, glCompileShader, etc.
}

void GPU3D::Render() {
    // Clear buffers
    std::fill(frameBuffer.begin(), frameBuffer.end(), clearColor);
    std::fill(depthBuffer.begin(), depthBuffer.end(), 1.0f);
    
    // Process and render polygons
    for (auto& poly : polygons) {
        ClipPolygon(poly);
        RasterizePolygon(poly);
    }
}

void GPU3D::ProcessCommand(uint32_t command) {
    uint32_t cmd = (command >> 24) & 0xFF;
    
    switch (cmd) {
        case 0x10: // MTX_MODE
            // Set matrix mode
            break;
        case 0x11: // MTX_PUSH
            if (matrixStackPointer < 31) {
                memcpy(matrixStack[matrixStackPointer], modelViewMatrix, sizeof(modelViewMatrix));
                matrixStackPointer++;
            }
            break;
        case 0x12: // MTX_POP
            if (matrixStackPointer > 0) {
                matrixStackPointer--;
                memcpy(modelViewMatrix, matrixStack[matrixStackPointer], sizeof(modelViewMatrix));
            }
            break;
        case 0x13: // MTX_STORE
            if (matrixStackPointer < 31) {
                memcpy(matrixStack[matrixStackPointer], modelViewMatrix, sizeof(modelViewMatrix));
            }
            break;
        case 0x14: // MTX_RESTORE
            if (matrixStackPointer > 0) {
                matrixStackPointer--;
                memcpy(modelViewMatrix, matrixStack[matrixStackPointer], sizeof(modelViewMatrix));
            }
            break;
        case 0x15: // MTX_IDENTITY
            MatrixIdentity(modelViewMatrix);
            break;
        case 0x16: // MTX_LOAD_4x4
            // Load 4x4 matrix
            break;
        case 0x17: // MTX_LOAD_4x3
            // Load 4x3 matrix
            break;
        case 0x18: // MTX_MULT_4x4
            // Multiply 4x4 matrix
            break;
        case 0x19: // MTX_MULT_4x3
            // Multiply 4x3 matrix
            break;
        case 0x1A: // MTX_MULT_3x3
            // Multiply 3x3 matrix
            break;
        case 0x1B: // MTX_SCALE
            // Scale matrix
            break;
        case 0x1C: // MTX_TRANS
            // Translate matrix
            break;
        case 0x20: // COLOR
            // Set vertex color
            break;
        case 0x21: // NORMAL
            // Set vertex normal
            break;
        case 0x22: // TEXCOORD
            // Set texture coordinates
            break;
        case 0x23: // VTX_16
            // Add vertex (16-bit)
            break;
        case 0x24: // VTX_10
            // Add vertex (10-bit)
            break;
        case 0x25: // VTX_XY
            // Add vertex (XY only)
            break;
        case 0x26: // VTX_XZ
            // Add vertex (XZ only)
            break;
        case 0x27: // VTX_YZ
            // Add vertex (YZ only)
            break;
        case 0x28: // VTX_DIFF
            // Add vertex (differential)
            break;
        case 0x29: // POLYGON_ATTR
            // Set polygon attributes
            break;
        case 0x2A: // TEXIMAGE_PARAM
            // Set texture parameters
            break;
        case 0x2B: // PLTT_BASE
            // Set palette base
            break;
        case 0x30: // DIF_AMB
            // Set diffuse/ambient
            break;
        case 0x31: // SPE_EMI
            // Set specular/emission
            break;
        case 0x32: // LIGHT_VECTOR
            // Set light vector
            break;
        case 0x33: // LIGHT_COLOR
            // Set light color
            break;
        case 0x34: // SHININESS
            // Set shininess table
            break;
        case 0x40: // BEGIN_VTXS
            // Begin vertex list
            break;
        case 0x41: // END_VTXS
            // End vertex list
            break;
        case 0x50: // SWAP_BUFFERS
            // Swap buffers
            break;
        case 0x60: // VIEWPORT
            // Set viewport
            break;
        case 0x70: // BOX_TEST
            // Box test
            break;
        case 0x71: // POS_TEST
            // Position test
            break;
        case 0x72: // VEC_TEST
            // Vector test
            break;
    }
}

void GPU3D::TransformVertex(Vertex& v) {
    // Transform vertex by model-view and projection matrices
    float vec[4] = {v.x, v.y, v.z, v.w};
    float result[4];
    
    // Apply model-view matrix
    for (int i = 0; i < 4; i++) {
        result[i] = 0;
        for (int j = 0; j < 4; j++) {
            result[i] += modelViewMatrix[i * 4 + j] * vec[j];
        }
    }
    
    // Apply projection matrix
    memcpy(vec, result, sizeof(vec));
    for (int i = 0; i < 4; i++) {
        result[i] = 0;
        for (int j = 0; j < 4; j++) {
            result[i] += projectionMatrix[i * 4 + j] * vec[j];
        }
    }
    
    // Perspective divide
    if (result[3] != 0) {
        v.x = result[0] / result[3];
        v.y = result[1] / result[3];
        v.z = result[2] / result[3];
        v.w = result[3];
    }
    
    // Viewport transform
    v.x = viewportX + (v.x + 1.0f) * 0.5f * viewportWidth;
    v.y = viewportY + (v.y + 1.0f) * 0.5f * viewportHeight;
}

void GPU3D::ClipPolygon(Polygon& poly) {
    // Simple clipping (would need proper 3D clipping in full implementation)
    // For now, just check if polygon is in view
}

void GPU3D::RasterizePolygon(const Polygon& poly) {
    if (poly.vertexCount < 3) return;
    
    // Simple triangle rasterization
    // In full implementation, would use proper scanline algorithm
    
    // Get vertices
    std::vector<Vertex> verts;
    for (uint32_t i = 0; i < poly.vertexCount; i++) {
        if (poly.vertices[i] < vertices.size()) {
            Vertex v = vertices[poly.vertices[i]];
            TransformVertex(v);
            verts.push_back(v);
        }
    }
    
    if (verts.size() < 3) return;
    
    // Rasterize as triangles
    for (size_t i = 1; i < verts.size() - 1; i++) {
        // Triangle: verts[0], verts[i], verts[i+1]
        // Simple bounding box rasterization
        float minX = std::min({verts[0].x, verts[i].x, verts[i+1].x});
        float maxX = std::max({verts[0].x, verts[i].x, verts[i+1].x});
        float minY = std::min({verts[0].y, verts[i].y, verts[i+1].y});
        float maxY = std::max({verts[0].y, verts[i].y, verts[i+1].y});
        
        minX = std::max(0.0f, minX);
        maxX = std::min((float)bufferWidth, maxX);
        minY = std::max(0.0f, minY);
        maxY = std::min((float)bufferHeight, maxY);
        
        for (int y = (int)minY; y < (int)maxY; y++) {
            for (int x = (int)minX; x < (int)maxX; x++) {
                // Check if point is inside triangle (barycentric coordinates)
                float v0x = verts[i].x - verts[0].x;
                float v0y = verts[i].y - verts[0].y;
                float v1x = verts[i+1].x - verts[0].x;
                float v1y = verts[i+1].y - verts[0].y;
                float v2x = x - verts[0].x;
                float v2y = y - verts[0].y;
                
                float dot00 = v0x * v0x + v0y * v0y;
                float dot01 = v0x * v1x + v0y * v1y;
                float dot02 = v0x * v2x + v0y * v2y;
                float dot11 = v1x * v1x + v1y * v1y;
                float dot12 = v1x * v2x + v1y * v2y;
                
                float invDenom = 1.0f / (dot00 * dot11 - dot01 * dot01);
                float u = (dot11 * dot02 - dot01 * dot12) * invDenom;
                float v = (dot00 * dot12 - dot01 * dot02) * invDenom;
                
                if (u >= 0 && v >= 0 && u + v <= 1) {
                    // Inside triangle
                    float z = verts[0].z * (1 - u - v) + verts[i].z * u + verts[i+1].z * v;
                    
                    int idx = y * bufferWidth + x;
                    if (z < depthBuffer[idx]) {
                        depthBuffer[idx] = z;
                        frameBuffer[idx] = poly.transparent ? 
                            BlendPixels(frameBuffer[idx], verts[0].color, poly.alpha) : 
                            verts[0].color;
                    }
                }
            }
        }
    }
}

uint32_t GPU3D::BlendPixels(uint32_t dst, uint32_t src, uint32_t alpha) {
    uint32_t r1 = (dst >> 16) & 0xFF;
    uint32_t g1 = (dst >> 8) & 0xFF;
    uint32_t b1 = dst & 0xFF;
    
    uint32_t r2 = (src >> 16) & 0xFF;
    uint32_t g2 = (src >> 8) & 0xFF;
    uint32_t b2 = src & 0xFF;
    
    uint32_t r = (r1 * (255 - alpha) + r2 * alpha) / 255;
    uint32_t g = (g1 * (255 - alpha) + g2 * alpha) / 255;
    uint32_t b = (b1 * (255 - alpha) + b2 * alpha) / 255;
    
    return 0xFF000000 | (r << 16) | (g << 8) | b;
}

void GPU3D::MatrixMultiply(float* result, const float* a, const float* b) {
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            result[i * 4 + j] = 0;
            for (int k = 0; k < 4; k++) {
                result[i * 4 + j] += a[i * 4 + k] * b[k * 4 + j];
            }
        }
    }
}

void GPU3D::MatrixIdentity(float* m) {
    memset(m, 0, 16 * sizeof(float));
    m[0] = m[5] = m[10] = m[15] = 1.0f;
}

void GPU3D::MatrixPerspective(float* m, float fov, float aspect, float near, float far) {
    float f = 1.0f / tan(fov * 0.5f * M_PI / 180.0f);
    
    m[0] = f / aspect;
    m[1] = 0;
    m[2] = 0;
    m[3] = 0;
    m[4] = 0;
    m[5] = f;
    m[6] = 0;
    m[7] = 0;
    m[8] = 0;
    m[9] = 0;
    m[10] = (far + near) / (near - far);
    m[11] = -1;
    m[12] = 0;
    m[13] = 0;
    m[14] = (2 * far * near) / (near - far);
    m[15] = 0;
}

// Additional methods
void GPU3D::LoadMatrix(uint32_t matrix, const float* data) {
    memcpy(modelViewMatrix, data, 16 * sizeof(float));
}

void GPU3D::MultMatrix(uint32_t matrix, const float* data) {
    float temp[16];
    MatrixMultiply(temp, modelViewMatrix, data);
    memcpy(modelViewMatrix, temp, 16 * sizeof(float));
}

void GPU3D::SetViewport(int x, int y, int width, int height) {
    viewportX = x;
    viewportY = y;
    viewportWidth = width;
    viewportHeight = height;
}

void GPU3D::SetProjection(float fov, float near, float far) {
    projectionFOV = fov;
    projectionNear = near;
    projectionFar = far;
    MatrixPerspective(projectionMatrix, fov, (float)viewportWidth / viewportHeight, near, far);
}

void GPU3D::ClearColor(uint32_t color) {
    clearColor = color;
}

void GPU3D::ClearDepth(uint32_t depth) {
    clearDepth = depth;
}

void GPU3D::ClearStencil(uint8_t stencil) {
    clearStencil = stencil;
}

void GPU3D::LoadTexture(uint32_t id, const uint8_t* data, int width, int height, int format) {
    // Load texture (simplified)
}

void GPU3D::LoadPalette(uint32_t id, const uint16_t* data, int size) {
    memcpy(&palettes[id * 256], data, size * sizeof(uint16_t));
}

