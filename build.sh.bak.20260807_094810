#!/bin/bash

# ============================================================
# BUILD & SNAPSHOT - V.E.I.N SPEEDCORE
# ============================================================

SNAPSHOT_DIR="snapshots"
DEBUG_DIR="DEBUG"
ARCHIVE_DIR="$SNAPSHOT_DIR/archive"
LATEST_DIR="$SNAPSHOT_DIR/latest"

mkdir -p "$DEBUG_DIR"
mkdir -p "$ARCHIVE_DIR"
mkdir -p "$LATEST_DIR"

TIMESTAMP=$(date +"%Y-%m-%d_%H-%M-%S")

# ============================================================
# 1. COMPILAR
# ============================================================
INCLUDES="-Iinclude/core -Iinclude/gameplay -Iinclude/systems -Iinclude/ui -Iextern/raylib"
SOURCES="src/core/*.c src/gameplay/*.c src/systems/*.c src/ui/*.c"
LIBS="extern/raylib/libraylib.a -lGL -lm -lpthread -ldl -lrt -lX11 -lXcursor -lXinerama -lXrandr"
COMPILE_OUTPUT=$(gcc $SOURCES $INCLUDES -std=c99 -O2 -o vein $LIBS 2>COMPILE_OUTPUT=$(gcc $SOURCES $INCLUDES -o vein $LIBS 2>&1)1)
COMPILE_STATUS=$?

# ============================================================
# 2. SI HAY ERROR - GUARDAR SNAPSHOT DE ERROR
# ============================================================
if [ $COMPILE_STATUS -ne 0 ]; then
    ERROR_FILE="$DEBUG_DIR/error_$TIMESTAMP.txt"
    
    {
        echo "COMPILACIÓN: $TIMESTAMP"
        echo "ESTADO: FALLIDA"
        echo ""
        echo "============================================================"
        echo "ERRORES DE COMPILACIÓN:"
        echo "============================================================"
        echo "$COMPILE_OUTPUT"
        echo ""
        echo "============================================================"
        echo "ARCHIVOS CON ERRORES Y SCRIPT DE BUILD:"
        echo "============================================================"
        
        # Extraer nombres de archivo del error
        ERROR_FILES=$(echo "$COMPILE_OUTPUT" | grep -oE '(src|include)/[a-zA-Z0-9_/.-]+\.[ch]' | grep -Evi 'cjson\.(c|h)' | sort -u)
        
        # Incluir el build.sh también
        echo ""
        echo "--- build.sh ---"
        cat "$0"
        
        for file in $ERROR_FILES; do
            if [ -f "$file" ]; then
                echo ""
                echo "RUTA: $(realpath "$file")"
                echo "LÍNEAS: $(wc -l < "$file")"
                echo "CONTENIDO:"
                cat "$file"
            fi
        done
    } > "$ERROR_FILE"
    
    echo ""
    echo "[ERROR] Compilación fallida."
    echo ""
    echo "=== RESUMEN DE ERRORES ==="
    echo "$COMPILE_OUTPUT" | grep "error:" | head -10
    ERROR_COUNT=$(echo "$COMPILE_OUTPUT" | grep -c "error:")
    echo "Total errores: $ERROR_COUNT"
    echo ""
    echo "[DEBUG] Snapshot de error guardada en: $ERROR_FILE"
    
    # Limitar a 50 snapshots de error
    ls -t "$DEBUG_DIR"/error_*.txt 2>/dev/null | tail -n +51 | xargs rm -f 2>/dev/null
    echo "[INFO] $(ls "$DEBUG_DIR" 2>/dev/null | grep -c 'error_')/50 snapshots de error en DEBUG/"
    
    exit 1
fi

# ============================================================
# 3. COMPILACIÓN EXITOSA - GENERAR SNAPSHOTS POR MÓDULO
# ============================================================
echo "[OK] Compilación exitosa."

# --- core ---
{
    echo "=== CORE ==="
    echo "--- build.sh ---"
    cat "$0"
    for f in src/core/*.c include/core/*.h; do
        [ -f "$f" ] || continue
        echo ""
        echo "--- $(basename $f) ---"
        cat "$f"
    done
} > "$LATEST_DIR/core.txt"

# --- gameplay ---
{
    echo "=== GAMEPLAY ==="
    for f in src/gameplay/*.c include/gameplay/*.h; do
        [ -f "$f" ] || continue
        echo ""
        echo "--- $(basename $f) ---"
        cat "$f"
    done
} > "$LATEST_DIR/gameplay.txt"

# --- systems ---
{
    echo "=== SYSTEMS ==="
    for f in src/systems/*.c include/systems/*.h; do
        [ -f "$f" ] || continue
        echo ""
        echo "--- $(basename $f) ---"
        cat "$f"
    done
} > "$LATEST_DIR/systems.txt"

# --- ui ---
{
    echo "=== UI ==="
    for f in src/ui/*.c include/ui/*.h; do
        [ -f "$f" ] || continue
        echo ""
        echo "--- $(basename $f) ---"
        cat "$f"
    done
} > "$LATEST_DIR/ui.txt"

# --- assets ---
{
    echo "=== ASSETS ==="
    for f in assets/data/cars/*.json assets/data/parts/*.json assets/data/cars_info.json; do
        [ -f "$f" ] || continue
        echo ""
        echo "--- $(basename $f) ---"
        cat "$f"
    done
} > "$LATEST_DIR/assets.txt"

echo "[SNAPSHOT] Módulos actualizados en $LATEST_DIR/"

# ============================================================
# 4. ARCHIVAR SI HAY CAMBIOS
# ============================================================
CHANGED=false
for mod in core gameplay systems ui assets; do
    if [ -f "$LATEST_DIR/$mod.txt" ]; then
        if [ ! -f "$ARCHIVE_DIR/latest/$mod.txt" ] || \
           ! diff -q "$LATEST_DIR/$mod.txt" "$ARCHIVE_DIR/latest/$mod.txt" > /dev/null 2>&1; then
            CHANGED=true
            break
        fi
    fi
done

if $CHANGED; then
    ARCHIVE_TIMESTAMP="$ARCHIVE_DIR/$TIMESTAMP"
    mkdir -p "$ARCHIVE_TIMESTAMP"
    cp "$LATEST_DIR"/*.txt "$ARCHIVE_TIMESTAMP/"
    echo "[ARCHIVE] Backup completo guardado en $ARCHIVE_TIMESTAMP"
    
    # Actualizar enlace simbólico "latest"
    rm -f "$ARCHIVE_DIR/latest"
    ln -sf "$TIMESTAMP" "$ARCHIVE_DIR/latest"
else
    echo "[SNAPSHOT] Sin cambios respecto al último backup."
fi

# Limitar a 50 archives históricos
ls -dt "$ARCHIVE_DIR"/*/ 2>/dev/null | tail -n +51 | xargs rm -rf 2>/dev/null
echo "[INFO] $(ls -1d "$ARCHIVE_DIR"/*/ 2>/dev/null | wc -l) archivos históricos"

# ============================================================
# 5. EJECUTAR
# ============================================================
echo "[OK] Ejecutando V.E.I.N Speedcore..."
./vein
