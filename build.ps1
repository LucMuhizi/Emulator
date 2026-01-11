# Build script for Nintendo DS Emulator

Write-Host "Building Nintendo DS Emulator..." -ForegroundColor Green

# Check for CMake
$cmakePath = $null
$possiblePaths = @(
    "C:\Program Files\CMake\bin\cmake.exe",
    "$env:LOCALAPPDATA\Programs\CMake\bin\cmake.exe",
    "$env:ProgramFiles\CMake\bin\cmake.exe",
    "cmake.exe"
)

foreach ($path in $possiblePaths) {
    if (Test-Path $path) {
        $cmakePath = $path
        Write-Host "Found CMake at: $cmakePath" -ForegroundColor Yellow
        break
    }
}

if (-not $cmakePath) {
    Write-Host "ERROR: CMake not found!" -ForegroundColor Red
    Write-Host "Please install CMake from https://cmake.org/download/" -ForegroundColor Yellow
    Write-Host "Or install it via: winget install Kitware.CMake" -ForegroundColor Yellow
    exit 1
}

# Create build directory
if (-not (Test-Path "build")) {
    New-Item -ItemType Directory -Path "build" | Out-Null
}

# Configure
Write-Host "`nConfiguring project..." -ForegroundColor Cyan
Push-Location build
& $cmakePath .. | Out-Host
if ($LASTEXITCODE -ne 0) {
    Write-Host "CMake configuration failed!" -ForegroundColor Red
    Pop-Location
    exit 1
}

# Build
Write-Host "`nBuilding project..." -ForegroundColor Cyan
& $cmakePath --build . --config Release | Out-Host
if ($LASTEXITCODE -ne 0) {
    Write-Host "Build failed!" -ForegroundColor Red
    Pop-Location
    exit 1
}

Pop-Location

Write-Host "`nBuild completed successfully!" -ForegroundColor Green
Write-Host "Executable location: build\Release\MelonDS_Clone.exe (or build\MelonDS_Clone.exe)" -ForegroundColor Yellow
Write-Host "`nTo run the emulator:" -ForegroundColor Cyan
Write-Host "  .\build\Release\MelonDS_Clone.exe <path_to_nds_rom>" -ForegroundColor White

