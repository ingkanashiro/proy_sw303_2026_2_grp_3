@echo off
if not exist "lib\raylib.h" (
    echo "lib\raylib.h" no existe
    exit /b 1
)

if not exist "lib\win\libraylib.a" (
    echo "lib\win64\libraylib.a" no existe
    exit /b 1
)

if not exist "bin" mkdir "bin"
if not exist "cache" mkdir "cache"

gcc "src/*.c" -I"include" -I"lib" -I"src" -L"lib/win" -lraylib -lgdi32 -lwinmm -static -Wall -Wextra -pedantic -O3 -o "bin/main.exe"

:: correr asi nomas, usualmente ./build.bat