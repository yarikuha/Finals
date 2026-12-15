@echo off
REM =====================================================================
REM build.bat - Memory Match game, one-click build (Windows)
REM
REM Requires: gcc (MinGW-w64) in PATH
REM If raylib 6.2 is missing, it will be downloaded automatically
REM into external\raylib\
REM
REM Usage: run build.bat from the repo root
REM Output: build\memory_test.exe (standalone test build, includes main)
REM =====================================================================

where gcc >nul 2>nul
if errorlevel 1 (
    echo [ERROR] gcc not found. Install MinGW-w64 and add it to PATH.
    exit /b 1
)

if not exist external\raylib\include\raylib.h (
    echo [INFO] raylib not found, downloading raylib-6.2_win64_mingw-w64.zip ...
    if not exist external mkdir external
    curl.exe -L -o external\raylib.zip https://github.com/raysan5/raylib/releases/download/6.2/raylib-6.2_win64_mingw-w64.zip
    if errorlevel 1 (
        echo [ERROR] Download failed. Check your network, or extract raylib manually into external\raylib\
        exit /b 1
    )
    tar -xf external\raylib.zip -C external
    move external\raylib-6.2_win64_mingw-w64 external\raylib >nul
    del external\raylib.zip
    echo [INFO] raylib extracted to external\raylib\
)

if not exist build mkdir build

gcc -std=c11 -Wall -Wextra -Werror -O2 -DTEST_MEMORY ^
    -Iexternal\raylib\include -Isrc ^
    src\games\memory.c ^
    -o build\memory_test.exe ^
    -Lexternal\raylib\lib -lraylib -lopengl32 -lgdi32 -lwinmm

if errorlevel 1 (
    echo [ERROR] Build failed.
    exit /b 1
)

echo [OK] Build succeeded: build\memory_test.exe
echo      Run it with: build\memory_test.exe
