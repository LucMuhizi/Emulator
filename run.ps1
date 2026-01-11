# Run script for Nintendo DS Emulator

param(
    [Parameter(Mandatory=$false)]
    [string]$RomPath = ""
)

$exePath = $null

# Check for executable in common build locations
$possiblePaths = @(
    "build\Release\MelonDS_Clone.exe",
    "build\MelonDS_Clone.exe",
    "build\Debug\MelonDS_Clone.exe"
)

foreach ($path in $possiblePaths) {
    if (Test-Path $path) {
        $exePath = $path
        break
    }
}

if (-not $exePath) {
    Write-Host "ERROR: Executable not found!" -ForegroundColor Red
    Write-Host "Please build the project first by running: .\build.ps1" -ForegroundColor Yellow
    exit 1
}

if ([string]::IsNullOrEmpty($RomPath)) {
    Write-Host "Usage: .\run.ps1 <path_to_nds_rom>" -ForegroundColor Yellow
    Write-Host "`nExample: .\run.ps1 game.nds" -ForegroundColor Cyan
    
    # Try to find a ROM file
    $romFiles = Get-ChildItem -Path . -Filter "*.nds" -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($romFiles) {
        Write-Host "`nFound ROM file: $($romFiles.FullName)" -ForegroundColor Green
        $RomPath = $romFiles.FullName
    } else {
        Write-Host "`nNo ROM files found. Please provide a path to a .nds ROM file." -ForegroundColor Yellow
        exit 1
    }
}

if (-not (Test-Path $RomPath)) {
    Write-Host "ERROR: ROM file not found: $RomPath" -ForegroundColor Red
    exit 1
}

Write-Host "Starting emulator with ROM: $RomPath" -ForegroundColor Green
& $exePath $RomPath

