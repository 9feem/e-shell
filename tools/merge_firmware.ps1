# E-Shell Merged Binary Generator (PowerShell)
$ErrorActionPreference = "Stop"
$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Definition
$RepoRoot = Resolve-Path "$ScriptDir\.."
$BuildDir = "$RepoRoot\.pio\build\esp32dev"
$OutputBin = "$RepoRoot\e-shell-v1.0.1-merged.bin"

$Bootloader = "$BuildDir\bootloader.bin"
$Partitions = "$BuildDir\partitions.bin"
$OtaData = "$BuildDir\ota_data_initial.bin"
$Firmware = "$BuildDir\firmware.bin"

$Esptool = "C:\Users\HP\.platformio\packages\tool-esptool\esptool.exe"
if (-not (Test-Path $Esptool)) {
    $Esptool = "esptool"
}

Write-Host "=== Merging E-Shell Binaries ==="
Write-Host "Output: $OutputBin"

& $Esptool --chip esp32 merge_bin -o "$OutputBin" --flash_mode dio --flash_freq 40m --flash_size 4MB 0x1000 "$Bootloader" 0x8000 "$Partitions" 0xd000 "$OtaData" 0x10000 "$Firmware"

if ($LASTEXITCODE -eq 0) {
    $size = (Get-Item "$OutputBin").Length
    Write-Host "SUCCESS: Generated $OutputBin ($size bytes) ready for offset 0x0" -ForegroundColor Green
} else {
    Write-Host "ERROR: Failed to merge binaries" -ForegroundColor Red
}
