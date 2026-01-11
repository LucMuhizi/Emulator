# Nintendo DS Emulator (MelonDS Clone)

A Nintendo DS emulator implementation inspired by MelonDS, featuring accurate ARM9/ARM7 CPU emulation, graphics rendering, audio, and input handling.

## Features

### Core Emulation
- **Complete ARM9 and ARM7 CPU emulation** - Full ARM and Thumb instruction sets
  - All data processing instructions (AND, ORR, ADD, SUB, etc.)
  - Load/Store instructions with all addressing modes
  - Load/Store Multiple (LDM/STM)
  - Branch and Branch with Link
  - Software Interrupt (SWI)
  - Coprocessor instructions
  - Complete condition code support
- **Complete NDS memory map implementation**
- **Accurate timing and synchronization** - Cycle-accurate CPU execution

### Graphics
- **2D graphics engines (A/B)** with hardware acceleration
  - Background rendering (all modes)
  - Sprite rendering
  - Window effects
  - Alpha blending
- **3D graphics engine** with OpenGL backend
  - Vertex transformation and lighting
  - Polygon rasterization
  - Texture mapping
  - Depth testing
  - Alpha blending

### Audio
- **Audio system** with 16 sound channels
- **Microphone input** support

### Hardware Features
- **DMA controller** - 4 channels with proper timing
- **Timer system** - 8 timers with prescalers and IRQ support
- **WiFi emulation** - Network packet handling
- **RTC (Real-Time Clock)** - System time tracking
- **Touchscreen and button input**
- **ROM and BIOS loading**

## Building

### Requirements
- CMake 3.15 or higher
- C++17 compatible compiler (GCC, Clang, or MSVC)
- SDL2 development libraries
- SDL2_image development libraries
- OpenGL

### Windows Build Instructions

1. Install dependencies using vcpkg or download SDL2 libraries manually
2. Open PowerShell or Command Prompt in the project directory
3. Run:
```powershell
mkdir build
cd build
cmake .. -DCMAKE_TOOLCHAIN_FILE=[path_to_vcpkg]/scripts/buildsystems/vcpkg.cmake
cmake --build . --config Release
```

### Linux Build Instructions

```bash
# Install dependencies (Ubuntu/Debian)
sudo apt-get install libsdl2-dev libsdl2-image-dev libgl1-mesa-dev cmake build-essential

# Build
mkdir build
cd build
cmake ..
cmake --build . -j$(nproc)
```

### macOS Build Instructions

```bash
# Install dependencies using Homebrew
brew install sdl2 sdl2_image cmake

# Build
mkdir build
cd build
cmake ..
cmake --build . -j$(sysctl -n hw.ncpu)
```

## Usage

```bash
# Basic usage (ROM only)
./MelonDS_Clone <path_to_nds_rom>

# With BIOS files (recommended for better compatibility)
./MelonDS_Clone <path_to_nds_rom> <path_to_arm9_bios> <path_to_arm7_bios>
```

### Controls

- **X** - A button
- **Z** - B button
- **Enter** - Start
- **Right Shift** - Select
- **Arrow Keys** - D-Pad
- **A** - L button
- **S** - R button
- **Q** - X button
- **W** - Y button
- **Mouse Click** - Touchscreen (on bottom screen)

## Architecture

- `src/core/` - Core emulator logic
- `src/cpu/` - ARM9 and ARM7 CPU emulation
- `src/memory/` - Memory management
- `src/gpu/` - Graphics processing
- `src/audio/` - Audio processing
- `src/input/` - Input handling
- `src/bios/` - BIOS and firmware handling

## License

This project is for educational purposes.

