# Setup Instructions for Nintendo DS Emulator

## Prerequisites

To build and run this emulator, you need:

1. **CMake** (3.15 or higher)
   - Download from: https://cmake.org/download/
   - Or install via: `winget install Kitware.CMake`
   - Make sure to add CMake to your PATH during installation

2. **C++ Compiler**
   - **Windows**: Visual Studio 2019 or later (with C++ workload)
     - Download: https://visualstudio.microsoft.com/
     - Or install Build Tools: https://visualstudio.microsoft.com/downloads/#build-tools-for-visual-studio-2022
   - **Alternative**: MinGW-w64
     - Download from: https://www.mingw-w64.org/downloads/

3. **SDL2 Libraries**
   - **Option 1**: Use vcpkg (recommended)
     ```powershell
     git clone https://github.com/Microsoft/vcpkg.git
     cd vcpkg
     .\bootstrap-vcpkg.bat
     .\vcpkg install sdl2 sdl2-image
     ```
   - **Option 2**: Download pre-built binaries
     - SDL2: https://github.com/libsdl-org/SDL/releases
     - SDL2_image: https://github.com/libsdl-org/SDL_image/releases
     - Extract and set environment variables

4. **OpenGL**
   - Usually comes with graphics drivers
   - No additional installation needed on Windows

## Quick Build (Using Build Script)

1. **Install CMake** (if not already installed)
   ```powershell
   # Using winget (if available)
   winget install Kitware.CMake
   
   # Or download from https://cmake.org/download/
   ```

2. **Install SDL2** (using vcpkg recommended)
   ```powershell
   # Clone vcpkg
   git clone https://github.com/Microsoft/vcpkg.git C:\vcpkg
   cd C:\vcpkg
   .\bootstrap-vcpkg.bat
   
   # Install SDL2
   .\vcpkg install sdl2:x64-windows sdl2-image:x64-windows
   ```

3. **Build the project**
   ```powershell
   # Run the build script
   .\build.ps1
   
   # Or manually:
   mkdir build
   cd build
   cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake
   cmake --build . --config Release
   ```

4. **Run the emulator**
   ```powershell
   # Using the run script
   .\run.ps1 <path_to_nds_rom>
   
   # Or directly:
   .\build\Release\MelonDS_Clone.exe <path_to_nds_rom>
   ```

## Manual Build Steps

### Windows (Visual Studio)

```powershell
# 1. Create build directory
mkdir build
cd build

# 2. Configure with CMake
cmake .. -DCMAKE_TOOLCHAIN_FILE=C:\vcpkg\scripts\buildsystems\vcpkg.cmake

# 3. Build
cmake --build . --config Release

# 4. Run
.\Release\MelonDS_Clone.exe <rom_file.nds>
```

### Windows (MinGW)

```powershell
# 1. Create build directory
mkdir build
cd build

# 2. Configure with CMake
cmake .. -G "MinGW Makefiles"

# 3. Build
cmake --build .

# 4. Run
.\MelonDS_Clone.exe <rom_file.nds>
```

## Troubleshooting

### CMake not found
- Make sure CMake is installed and added to PATH
- Restart your terminal after installation
- Try using full path: `"C:\Program Files\CMake\bin\cmake.exe"`

### SDL2 not found
- Make sure SDL2 is installed via vcpkg or manually
- If using vcpkg, specify the toolchain file: `-DCMAKE_TOOLCHAIN_FILE=<vcpkg_path>\scripts\buildsystems\vcpkg.cmake`
- Or set `SDL2_DIR` environment variable to SDL2 installation directory

### Compiler not found
- Install Visual Studio with C++ workload
- Or install MinGW-w64
- Make sure compiler is in PATH

### OpenGL errors
- Update your graphics drivers
- Make sure you have a graphics card with OpenGL support

## Running Without Building

If you have a pre-built executable, you can run it directly:

```powershell
.\MelonDS_Clone.exe <rom_file.nds>
```

## Getting ROM Files

**Note**: You must own the original game cartridges to legally use ROM files. This emulator is for educational purposes and personal use only.

You can create ROM files from your own Nintendo DS game cartridges using a device like the R4 card or similar flash cart readers.

