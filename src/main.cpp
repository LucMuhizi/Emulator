#include <SDL2/SDL.h>
#include <SDL2/SDL_opengl.h>
#include <iostream>
#include <string>
#include <cstring>
#include "emulator.h"
#include "input/input.h"

const int SCREEN_WIDTH = 512;  // 256 * 2 (both screens side by side)
const int SCREEN_HEIGHT = 384; // 192 * 2 (both screens stacked)

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <nds_rom_file>" << std::endl;
        return 1;
    }
    
    // Initialize SDL
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) < 0) {
        std::cerr << "SDL initialization failed: " << SDL_GetError() << std::endl;
        return 1;
    }
    
    // Create window
    SDL_Window* window = SDL_CreateWindow(
        "Nintendo DS Emulator",
        SDL_WINDOWPOS_UNDEFINED,
        SDL_WINDOWPOS_UNDEFINED,
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );
    
    if (!window) {
        std::cerr << "Window creation failed: " << SDL_GetError() << std::endl;
        SDL_Quit();
        return 1;
    }
    
    // Create OpenGL context
    SDL_GLContext glContext = SDL_GL_CreateContext(window);
    if (!glContext) {
        std::cerr << "OpenGL context creation failed: " << SDL_GetError() << std::endl;
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    
    // Set up OpenGL
    glEnable(GL_TEXTURE_2D);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    
    // Create texture for framebuffer
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    
    // Create emulator
    Emulator emulator;
    
    // Load ROM
    std::string romPath = argv[1];
    if (!emulator.LoadROM(romPath)) {
        std::cerr << "Failed to load ROM" << std::endl;
        SDL_GL_DeleteContext(glContext);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    
    // Optional: Load BIOS files if provided
    if (argc >= 4) {
        std::string arm9Bios = argv[2];
        std::string arm7Bios = argv[3];
        emulator.LoadBIOS(arm9Bios, arm7Bios);
    }
    
    // Create framebuffer and set it in GPU
    uint32_t* frameBuffer = new uint32_t[256 * 192 * 2]; // Both screens
    memset(frameBuffer, 0, 256 * 192 * 2 * sizeof(uint32_t));
    
    // Set framebuffer in emulator
    emulator.SetFrameBuffer(frameBuffer, 256 * 2, 192);
    
    // Set up frame callback to update texture
    emulator.SetFrameCallback([&](uint32_t* buffer, int width, int height) {
        // Update texture
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, buffer);
    });
    
    // Start emulator
    emulator.Run();
    
    // Main loop
    bool running = true;
    SDL_Event event;
    
    while (running) {
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    running = false;
                    break;
                    
                case SDL_KEYDOWN:
                    switch (event.key.keysym.sym) {
                        case SDLK_x: emulator.OnKeyDown(Input::KEY_A); break;
                        case SDLK_z: emulator.OnKeyDown(Input::KEY_B); break;
                        case SDLK_RETURN: emulator.OnKeyDown(Input::KEY_START); break;
                        case SDLK_RSHIFT: emulator.OnKeyDown(Input::KEY_SELECT); break;
                        case SDLK_UP: emulator.OnKeyDown(Input::KEY_UP); break;
                        case SDLK_DOWN: emulator.OnKeyDown(Input::KEY_DOWN); break;
                        case SDLK_LEFT: emulator.OnKeyDown(Input::KEY_LEFT); break;
                        case SDLK_RIGHT: emulator.OnKeyDown(Input::KEY_RIGHT); break;
                        case SDLK_a: emulator.OnKeyDown(Input::KEY_L); break;
                        case SDLK_s: emulator.OnKeyDown(Input::KEY_R); break;
                        case SDLK_q: emulator.OnKeyDown(Input::KEY_X); break;
                        case SDLK_w: emulator.OnKeyDown(Input::KEY_Y); break;
                    }
                    break;
                    
                case SDL_KEYUP:
                    switch (event.key.keysym.sym) {
                        case SDLK_x: emulator.OnKeyUp(Input::KEY_A); break;
                        case SDLK_z: emulator.OnKeyUp(Input::KEY_B); break;
                        case SDLK_RETURN: emulator.OnKeyUp(Input::KEY_START); break;
                        case SDLK_RSHIFT: emulator.OnKeyUp(Input::KEY_SELECT); break;
                        case SDLK_UP: emulator.OnKeyUp(Input::KEY_UP); break;
                        case SDLK_DOWN: emulator.OnKeyUp(Input::KEY_DOWN); break;
                        case SDLK_LEFT: emulator.OnKeyUp(Input::KEY_LEFT); break;
                        case SDLK_RIGHT: emulator.OnKeyUp(Input::KEY_RIGHT); break;
                        case SDLK_a: emulator.OnKeyUp(Input::KEY_L); break;
                        case SDLK_s: emulator.OnKeyUp(Input::KEY_R); break;
                        case SDLK_q: emulator.OnKeyUp(Input::KEY_X); break;
                        case SDLK_w: emulator.OnKeyUp(Input::KEY_Y); break;
                    }
                    break;
                    
                case SDL_MOUSEBUTTONDOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        int x = event.button.x;
                        int y = event.button.y;
                        // Map screen coordinates to DS touchscreen (bottom screen)
                        if (y > SCREEN_HEIGHT / 2) {
                            int touchX = (x * 256) / SCREEN_WIDTH;
                            int touchY = ((y - SCREEN_HEIGHT / 2) * 192) / (SCREEN_HEIGHT / 2);
                            emulator.OnTouch(touchX, touchY);
                        }
                    }
                    break;
                    
                case SDL_MOUSEBUTTONUP:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        emulator.OnTouchRelease();
                    }
                    break;
            }
        }
        
        // Render
        glClear(GL_COLOR_BUFFER_BIT);
        
        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, -1, 1);
        
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        
        glBindTexture(GL_TEXTURE_2D, texture);
        glBegin(GL_QUADS);
        glTexCoord2f(0.0f, 0.0f); glVertex2f(0, 0);
        glTexCoord2f(1.0f, 0.0f); glVertex2f(SCREEN_WIDTH, 0);
        glTexCoord2f(1.0f, 1.0f); glVertex2f(SCREEN_WIDTH, SCREEN_HEIGHT);
        glTexCoord2f(0.0f, 1.0f); glVertex2f(0, SCREEN_HEIGHT);
        glEnd();
        
        SDL_GL_SwapWindow(window);
        
        SDL_Delay(16); // ~60 FPS
    }
    
    // Cleanup
    emulator.Stop();
    delete[] frameBuffer;
    glDeleteTextures(1, &texture);
    SDL_GL_DeleteContext(glContext);
    SDL_DestroyWindow(window);
    SDL_Quit();
    
    return 0;
}

