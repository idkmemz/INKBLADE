@echo off
setlocal enabledelayedexpansion

where g++ >nul 2>nul
if %errorlevel%==0 (
    echo Building with g++...
    g++ -std=c++20 -O2 -Wall -Wextra -DUNICODE -D_UNICODE -municode -mwindows -static -Isrc src/main.cpp src/data.cpp src/audio.cpp src/renderer.cpp src/game.cpp -lgdiplus -lwinmm -lgdi32 -luser32 -o Inkblade.exe
    if %errorlevel%==0 (
        echo Build succeeded: Inkblade.exe
        exit /b 0
    )
    exit /b 1
)

where clang++ >nul 2>nul
if %errorlevel%==0 (
    echo Building with clang++...
    clang++ -std=c++20 -O2 -Wall -Wextra -Isrc src/main.cpp src/data.cpp src/audio.cpp src/renderer.cpp src/game.cpp -lgdiplus -lwinmm -lgdi32 -luser32 -Wl,/SUBSYSTEM:WINDOWS -o Inkblade.exe
    if %errorlevel%==0 (
        echo Build succeeded: Inkblade.exe
        exit /b 0
    )
    exit /b 1
)

set "VS_VCVARS="
if exist "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" (
    set "VS_VCVARS=C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"
) else if exist "C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat" (
    set "VS_VCVARS=C:\Program Files\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
)

if not "%VS_VCVARS%"=="" (
    echo Initializing MSVC environment...
    call "%VS_VCVARS%" >nul
    cl /std:c++20 /O2 /MT /EHsc /W4 /DUNICODE /D_UNICODE /Isrc src\main.cpp src\data.cpp src\audio.cpp src\renderer.cpp src\game.cpp /Fe:Inkblade.exe user32.lib gdi32.lib gdiplus.lib winmm.lib /link /SUBSYSTEM:WINDOWS
    if %errorlevel%==0 (
        echo Build succeeded: Inkblade.exe
        exit /b 0
    )
    exit /b 1
)

echo ERROR: No C++ compiler found (checked g++, clang++, and Visual Studio 2022 C++ tools).
echo Install either:
echo   1) Visual Studio 2022 "Desktop development with C++" workload, OR
echo   2) MSYS2 / MinGW-w64 (g++)
exit /b 1
