#!/bin/bash
set -eu

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
RAYLIB_SRC="${1:-/home/ansmoun/Descargas/raylib/src}"
EXTERN_DIR="$PROJECT_DIR/extern/raylib"
BUILD_SH="$PROJECT_DIR/build.sh"

echo "[INIT] Proyecto: $PROJECT_DIR"
echo "[INIT] Raylib src: $RAYLIB_SRC"

if [ ! -f "$RAYLIB_SRC/libraylib.a" ]; then
    echo "[ERROR] Falta $RAYLIB_SRC/libraylib.a"
    exit 1
fi

if [ ! -f "$RAYLIB_SRC/raylib.h" ]; then
    echo "[ERROR] Falta $RAYLIB_SRC/raylib.h"
    exit 1
fi

if [ ! -f "$BUILD_SH" ]; then
    echo "[ERROR] Falta $BUILD_SH"
    exit 1
fi

mkdir -p "$EXTERN_DIR"
cp -f "$RAYLIB_SRC/libraylib.a" "$EXTERN_DIR/libraylib.a"
cp -f "$RAYLIB_SRC/raylib.h" "$EXTERN_DIR/raylib.h"

if [ -f "$RAYLIB_SRC/rlgl.h" ]; then
    cp -f "$RAYLIB_SRC/rlgl.h" "$EXTERN_DIR/rlgl.h"
fi

if [ -f "$RAYLIB_SRC/raymath.h" ]; then
    cp -f "$RAYLIB_SRC/raymath.h" "$EXTERN_DIR/raymath.h"
fi

if [ -f "$RAYLIB_SRC/raudio.h" ]; then
    cp -f "$RAYLIB_SRC/raudio.h" "$EXTERN_DIR/raudio.h"
fi

BACKUP="$PROJECT_DIR/build.sh.bak.$(date +%Y%m%d_%H%M%S)"
cp -f "$BUILD_SH" "$BACKUP"
echo "[OK] Backup creado: $BACKUP"

LINE21="$(sed -n '21p' "$BUILD_SH")"
LINE23="$(sed -n '23p' "$BUILD_SH")"
LINE24="$(sed -n '24p' "$BUILD_SH")"

if ! printf '%s\n' "$LINE21" | grep -q 'INCLUDES='; then
    echo "[ERROR] Línea 21 inesperada: $LINE21"
    exit 1
fi

if ! printf '%s\n' "$LINE23" | grep -q 'LIBS='; then
    echo "[ERROR] Línea 23 inesperada: $LINE23"
    exit 1
fi

if ! printf '%s\n' "$LINE24" | grep -q 'COMPILE_OUTPUT='; then
    echo "[ERROR] Línea 24 inesperada: $LINE24"
    exit 1
fi

sed -i '21s|.*|INCLUDES="-Iinclude/core -Iinclude/gameplay -Iinclude/systems -Iinclude/ui -Iextern/raylib"|' "$BUILD_SH"
sed -i '23s|.*|LIBS="extern/raylib/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11 -lXcursor -lXinerama -lXrandr"|' "$BUILD_SH"
sed -i '24s|.*|COMPILE_OUTPUT=$(gcc $SOURCES $INCLUDES -std=c99 -O2 -o vein $LIBS 2>&1)|' "$BUILD_SH"

echo "[PATCH] build.sh actualizado."
echo "[PATCH] Línea 21: INCLUDES -> extern/raylib"
echo "[PATCH] Línea 23: LIBS -> libraylib.a estático"
echo "[PATCH] Línea 24: gcc -> -std=c99 -O2"
echo "[OK] Ejecuta ahora: ./build.sh"
