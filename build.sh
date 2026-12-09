if [ ! -f "lib/raylib.h" ]; then
    echo "'lib/raylib.h' no existe"
    exit 1
fi
if [ ! -f "lib/linux/libraylib.a" ]; then
    echo "'lib/linux/libraylib.a' no existe"
    exit 1
fi

mkdir -p bin
mkdir -p cache

gcc src/*.c -I"include" -I"lib" -I"src" -L"lib/linux" -lraylib -lGL -lm -lpthread -ldl -lrt -lX11 -Wall -Wextra -pedantic -O3 -o "bin/main"

# hacer chmod +x build.sh la primera vez
# de ahi en adelante nomas haces ./build.sh para compilar``