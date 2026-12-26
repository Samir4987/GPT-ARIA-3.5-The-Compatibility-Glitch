@echo off
setlocal
where g++ >nul 2>nul
if errorlevel 1 (
  echo ERROR: g++ was not found. Add your MinGW bin folder to PATH.
  pause
  exit /b 1
)
echo Building GPT x ARIA 3.5 - Milestone 5 (32-bit Windows)...
g++ -std=c++17 -O2 -m32 -s -static -static-libgcc -static-libstdc++ -mwindows main.cpp -o GPT_Aria_Compatibility_Glitch.exe -lgdi32 -luser32 -lkernel32 -lwinmm -lgdiplus
if errorlevel 1 (
  echo Build failed. Confirm that your compiler supports i686 / -m32.
  pause
  exit /b 1
)
echo Build successful: GPT_Aria_Compatibility_Glitch.exe
pause
