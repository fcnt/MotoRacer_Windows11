@echo off
setlocal
cd /d "%~dp0"
if errorlevel 1 exit /b 1
set "MOTO_RACER_DISC=%~dp0Moto Racer Disc.iso"
powershell.exe -NoProfile -NonInteractive -Command "$ErrorActionPreference='Stop'; $image=$env:MOTO_RACER_DISC; if (-not (Get-DiskImage -ImagePath $image).Attached) { Mount-DiskImage -ImagePath $image -StorageType ISO | Out-Null }"
if errorlevel 1 (
    echo Could not mount Moto Racer Disc.iso. Open it in Explorer and choose Mount.
    pause
    exit /b 1
)
start "" "%~dp0MOTO.EXE" -D3D -us -fullscreen
