#include "tuning_menu.h"
#include "raylib.h"
#include "input.h"
#include "ui_core.h"
#include "garage.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

// ============================================================
// PANTALLAS INTERNAS
// ============================================================
typedef enum {
    SCREEN_HOME,
    SCREEN_CATEGORIES,
    SCREEN_PARTS_LIST,
    SCREEN_DETAIL,
} TuningScreen;

static TuningScreen currentScreen = SCREEN_HOME;
static int homeSelection = 0;
static int categorySelection = 0;
static int partSelection = 0;
static PartCategory selectedCategory = PART_CATEGORY_ENGINE;
static int selectedPartId = 0;
static bool showConfirm = false;

static const Part* partsList[20];
static int partsCount = 0;

// ============================================================
// UTILIDADES
// ============================================================
static void LoadPartsForCategory(PartCategory cat) {
    selectedCategory = cat;
    partsCount = GetPartsByCategory(cat, partsList, 20);
    partSelection = 0;
    if (partsCount > 0) selectedPartId = partsList[0]->id;
}

// ============================================================
// INICIALIZACIÓN
// ============================================================
void InitTuningMenu(void) {
    currentScreen = SCREEN_HOME;
    homeSelection = 0;
    categorySelection = 0;
    partSelection = 0;
    selectedPartId = 0;
    showConfirm = false;
    partsCount = 0;
}

// ============================================================
// UPDATE
// ============================================================
void UpdateTuningMenu(GameState *state, Car *playerCar) {
    if (playerCar == NULL || playerCar->tuning == NULL) return;

    // Overlay de confirmación
    if (showConfirm) {
        if (IsKeyPressed(KEY_ENTER)) {
            showConfirm = false;
            SetPartInstalled(playerCar->tuning, selectedCategory, selectedPartId);
            ApplyTuningToCar(playerCar, playerCar->tuning);
            LoadPartsForCategory(selectedCategory);
            currentScreen = SCREEN_PARTS_LIST;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            showConfirm = false;
        }
        return;
    }

    // ESC para volver
    if (IsKeyPressed(KEY_ESCAPE)) {
        switch (currentScreen) {
            case SCREEN_HOME:       *state = GAME_STATE_GARAGE; break;
            case SCREEN_CATEGORIES: currentScreen = SCREEN_HOME; break;
            case SCREEN_PARTS_LIST: currentScreen = SCREEN_CATEGORIES; break;
            case SCREEN_DETAIL:     currentScreen = SCREEN_PARTS_LIST; break;
        }
        return;
    }

    // Navegación según pantalla
    switch (currentScreen) {
        case SCREEN_HOME:
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) 
                homeSelection = (homeSelection + 1) % 5;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))   
                homeSelection = (homeSelection - 1 + 5) % 5;
            if (IsKeyPressed(KEY_ENTER) && homeSelection == 0) {
                currentScreen = SCREEN_CATEGORIES;
                categorySelection = 0;
            }
            break;

        case SCREEN_CATEGORIES:
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) 
                categorySelection = (categorySelection + 1) % 8;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))   
                categorySelection = (categorySelection - 1 + 8) % 8;
            if (IsKeyPressed(KEY_ENTER)) {
                LoadPartsForCategory((PartCategory)categorySelection);
                currentScreen = SCREEN_PARTS_LIST;
            }
            break;

        case SCREEN_PARTS_LIST:
            if (partsCount == 0) break;
            if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) 
                partSelection = (partSelection + 1) % partsCount;
            if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W))   
                partSelection = (partSelection - 1 + partsCount) % partsCount;
            if (partSelection >= 0 && partSelection < partsCount) {
                selectedPartId = partsList[partSelection]->id;
            }
            if (IsKeyPressed(KEY_ENTER)) {
                currentScreen = SCREEN_DETAIL;
            }
            break;

        case SCREEN_DETAIL:
            if (IsKeyPressed(KEY_ENTER)) {
                int equippedId = GetInstalledPartId(playerCar->tuning, selectedCategory);
                if (equippedId == selectedPartId) {
                    currentScreen = SCREEN_PARTS_LIST;
                } else {
                    showConfirm = true;
                }
            }
            break;
    }
}

// ============================================================
// DRAW: HOME
// ============================================================
static void DrawHome(const Car *playerCar) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int cx = sw / 2;
    int y = 90;

    const char* carName = GetSelectedCarName();
    DrawText(carName, cx - MeasureText(carName, 16)/2, y, 16, GOLD);
    y += 28;

    DrawText("TUNING - Centro de Mando", cx - MeasureText("TUNING - Centro de Mando", 22)/2, y, 22, GOLD);
    y += 40;

    DrawText(TextFormat("Velocidad Max: %.0f km/h", playerCar->maxSpeed * 3.6f), cx - 120, y, 14, LIGHTGRAY);
    y += 18;
    DrawText(TextFormat("Aceleracion: %.1f", playerCar->acceleration), cx - 120, y, 14, LIGHTGRAY);
    y += 18;
    DrawText(TextFormat("Frenado: %.1f", playerCar->braking), cx - 120, y, 14, LIGHTGRAY);
    y += 18;
    DrawText(TextFormat("Manejo: %.1f", playerCar->turnSpeed), cx - 120, y, 14, LIGHTGRAY);
    y += 18;
    DrawText(TextFormat("Peso: %.0f kg", playerCar->weight), cx - 120, y, 14, LIGHTGRAY);
    y += 30;

    const char* labels[] = {
        "PIEZAS",
        "VISUALES (proximo)",
        "REGLAJES (proximo)",
        "REPARACIONES (proximo)",
        "PRESETS (proximo)"
    };

    for (int i = 0; i < 5; i++) {
        bool sel = (i == homeSelection);
        bool avail = (i == 0);

        if (sel) {
            DrawRectangle(cx - 160, y - 4, 320, 30, Fade(RED, 0.25f));
            DrawRectangleLines(cx - 160, y - 4, 320, 30, RED);
        }

        Color c = avail ? (sel ? RAYWHITE : LIGHTGRAY) : DARKGRAY;
        DrawText(labels[i], cx - MeasureText(labels[i], 18)/2, y, 18, c);
        y += 38;
    }

    DrawText("Saldo: $5,200", 20, sh - 60, 14, GOLD);
}

// ============================================================
// DRAW: CATEGORÍAS
// ============================================================
static void DrawCategories(const Car *playerCar) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int cx = sw / 2;
    int y = 90;

    DrawText("PIEZAS - Categorias", cx - MeasureText("PIEZAS - Categorias", 22)/2, y, 22, GOLD);
    y += 40;

    const char* catNames[] = {
        "MOTOR", "TURBO", "TRANSMISION", "SUSPENSION",
        "NEUMATICOS", "FRENOS", "ECU", "NITRO"
    };

    for (int i = 0; i < 8; i++) {
        bool sel = (i == categorySelection);
        int equippedId = 0;
        if (playerCar->tuning != NULL) {
            equippedId = GetInstalledPartId(playerCar->tuning, (PartCategory)i);
        }
        const Part* eq = GetPartById(equippedId);
        const char* eqName = (eq != NULL) ? eq->name : "Stock";

        if (sel) {
            DrawRectangle(cx - 200, y - 4, 400, 28, Fade(RED, 0.25f));
            DrawRectangleLines(cx - 200, y - 4, 400, 28, RED);
        }

        Color nameC = sel ? RAYWHITE : LIGHTGRAY;
        Color partC = (equippedId > 0) ? GOLD : Fade(LIGHTGRAY, 0.6f);

        DrawText(catNames[i], cx - 180, y, 15, nameC);
        DrawText(eqName, cx + 20, y, 13, partC);
        y += 34;
    }

    DrawText("Saldo: $5,200", 20, sh - 60, 14, GOLD);
}

// ============================================================
// DRAW: LISTA DE PIEZAS (REDISEÑADA)
// ============================================================
static void DrawPartsList(const Car *playerCar) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int leftW = (int)(sw * 0.30f);
    int rightX = leftW + 20;
    int rightW = sw - rightX - 20;
    int startY = 60;
    int bottomY = sh - 70;

    // Panel izquierdo: info del coche
    UIPanel leftPanel = { {10, startY, leftW, bottomY - startY}, Fade(BLACK, 0.6f), RED, 1.0f };
    UIDrawPanel(leftPanel);

    const char* carName = GetSelectedCarName();
    int lx = 20, ly = startY + 10;
    DrawText("VEHICULO", lx, ly, 14, GOLD); ly += 20;
    DrawText(carName, lx, ly, 13, LIGHTGRAY); ly += 18;

    // Stats base
    DrawText("Stats base:", lx, ly, 12, GOLD); ly += 16;
    DrawText(TextFormat("Vel: %.0f km/h", playerCar->maxSpeed * 3.6f), lx, ly, 12, LIGHTGRAY); ly += 14;
    DrawText(TextFormat("Acl: %.1f", playerCar->acceleration), lx, ly, 12, LIGHTGRAY); ly += 14;
    DrawText(TextFormat("Frn: %.1f", playerCar->braking), lx, ly, 12, LIGHTGRAY); ly += 14;
    DrawText(TextFormat("Man: %.1f", playerCar->turnSpeed), lx, ly, 12, LIGHTGRAY); ly += 18;

    // Efectos de la pieza seleccionada
    const Part* selPart = GetPartById(selectedPartId);
    if (selPart != NULL) {
        DrawText("Efectos:", lx, ly, 12, GOLD); ly += 16;
        char effects[128] = "";
        switch (selectedCategory) {
            case PART_CATEGORY_ENGINE:
                if (selPart->accelMultiplier != 1.0f) sprintf(effects, "Acel %+.0f%%", (selPart->accelMultiplier-1)*100);
                if (selPart->maxSpeedMultiplier != 1.0f) {
                    char tmp[32]; sprintf(tmp, " VelMax %+.0f%%", (selPart->maxSpeedMultiplier-1)*100); strcat(effects, tmp);
                }
                break;
            case PART_CATEGORY_TURBO:
                if (selPart->accelMultiplier != 1.0f) sprintf(effects, "Acel %+.0f%%", (selPart->accelMultiplier-1)*100);
                if (selPart->maxSpeedMultiplier != 1.0f) {
                    char tmp[32]; sprintf(tmp, " VelMax %+.0f%%", (selPart->maxSpeedMultiplier-1)*100); strcat(effects, tmp);
                }
                if (selPart->turboLag > 0) {
                    char tmp[32]; sprintf(tmp, " Lag %.2fs", selPart->turboLag); strcat(effects, tmp);
                }
                break;
            case PART_CATEGORY_SUSPENSION:
                if (selPart->handlingMultiplier != 1.0f) sprintf(effects, "Manejo %+.0f%%", (selPart->handlingMultiplier-1)*100);
                if (selPart->gripMultiplier != 1.0f) {
                    char tmp[32]; sprintf(tmp, " Agarre %+.0f%%", (selPart->gripMultiplier-1)*100); strcat(effects, tmp);
                }
                break;
            case PART_CATEGORY_TRANSMISSION:
                if (selPart->handlingMultiplier != 1.0f) sprintf(effects, "Manejo %+.0f%%", (selPart->handlingMultiplier-1)*100);
                break;
            case PART_CATEGORY_TIRES:
                if (selPart->gripMultiplier != 1.0f) sprintf(effects, "Agarre %+.0f%%", (selPart->gripMultiplier-1)*100);
                break;
            case PART_CATEGORY_BRAKES:
                if (selPart->brakingMultiplier != 1.0f) sprintf(effects, "Frenado %+.0f%%", (selPart->brakingMultiplier-1)*100);
                break;
            case PART_CATEGORY_ECU:
                if (selPart->accelMultiplier != 1.0f) sprintf(effects, "Acel %+.0f%%", (selPart->accelMultiplier-1)*100);
                if (selPart->maxSpeedMultiplier != 1.0f) {
                    char tmp[32]; sprintf(tmp, " VelMax %+.0f%%", (selPart->maxSpeedMultiplier-1)*100); strcat(effects, tmp);
                }
                break;
            case PART_CATEGORY_NITRO:
                if (selPart->nitroBoost > 1.0f) sprintf(effects, "Potencia +%.0f%%", (selPart->nitroBoost-1)*100);
                if (selPart->nitroDuration > 0) {
                    char tmp[32]; sprintf(tmp, " %.1fs", selPart->nitroDuration); strcat(effects, tmp);
                }
                break;
            default: break;
        }
        DrawText(effects, lx, ly, 11, LIME); ly += 14;
    }

    // Panel derecho: tabla de piezas
    UIPanel rightPanel = { {rightX, startY, rightW, bottomY - startY}, Fade(BLACK, 0.6f), RED, 1.0f };
    UIDrawPanel(rightPanel);

    const char* catTitle = GetPartCategoryName(selectedCategory);
    int rx = rightX + 15, ry = startY + 10;
    DrawText(TextFormat("%s DISPONIBLES", catTitle), rx, ry, 18, GOLD); ry += 28;

    // Cabecera
    DrawText("Nombre", rx, ry, 12, LIGHTGRAY);
    DrawText("Precio", rx + 190, ry, 12, LIGHTGRAY);
    DrawText("Peso", rx + 270, ry, 12, LIGHTGRAY);
    DrawText("Efectos", rx + 330, ry, 12, LIGHTGRAY);
    ry += 16;
    DrawLine(rx, ry, rx + rightW - 30, ry, Fade(WHITE, 0.2f));
    ry += 6;

    for (int i = 0; i < partsCount; i++) {
        bool sel = (i == partSelection);
        const Part* p = partsList[i];
        int equippedId = GetInstalledPartId(playerCar->tuning, selectedCategory);
        bool isEq = (p->id == equippedId);

        if (sel) {
            DrawRectangle(rx - 4, ry - 2, rightW - 20, 20, Fade(RED, 0.25f));
        }

        Color c = sel ? RAYWHITE : LIGHTGRAY;
        if (isEq) c = GOLD;

        DrawText(p->name, rx, ry, 13, c);
        DrawText(TextFormat("$%.0f", p->price), rx + 190, ry, 12, c);
        DrawText(TextFormat("%+.0f kg", p->weight), rx + 270, ry, 12, c);

        // Efectos relevantes (misma lógica que arriba pero resumida)
        char fx[64] = "";
        switch (selectedCategory) {
            case PART_CATEGORY_ENGINE:
            case PART_CATEGORY_TURBO:
            case PART_CATEGORY_ECU:
                if (p->accelMultiplier != 1.0f) sprintf(fx, "Acl%+.0f%%", (p->accelMultiplier-1)*100);
                if (p->maxSpeedMultiplier != 1.0f) {
                    char t[16]; sprintf(t, " Vel%+.0f%%", (p->maxSpeedMultiplier-1)*100); strcat(fx, t);
                }
                if (selectedCategory == PART_CATEGORY_TURBO && p->turboLag > 0) {
                    char t[16]; sprintf(t, " L%.2f", p->turboLag); strcat(fx, t);
                }
                break;
            case PART_CATEGORY_SUSPENSION:
                if (p->handlingMultiplier != 1.0f) sprintf(fx, "Man%+.0f%%", (p->handlingMultiplier-1)*100);
                if (p->gripMultiplier != 1.0f) {
                    char t[16]; sprintf(t, " Gri%+.0f%%", (p->gripMultiplier-1)*100); strcat(fx, t);
                }
                break;
            case PART_CATEGORY_TRANSMISSION:
                if (p->handlingMultiplier != 1.0f) sprintf(fx, "Man%+.0f%%", (p->handlingMultiplier-1)*100);
                break;
            case PART_CATEGORY_TIRES:
                if (p->gripMultiplier != 1.0f) sprintf(fx, "Gri%+.0f%%", (p->gripMultiplier-1)*100);
                break;
            case PART_CATEGORY_BRAKES:
                if (p->brakingMultiplier != 1.0f) sprintf(fx, "Fre%+.0f%%", (p->brakingMultiplier-1)*100);
                break;
            case PART_CATEGORY_NITRO:
                if (p->nitroBoost > 1.0f) sprintf(fx, "Pot%+.0f%%", (p->nitroBoost-1)*100);
                if (p->nitroDuration > 0) {
                    char t[16]; sprintf(t, " %.1fs", p->nitroDuration); strcat(fx, t);
                }
                break;
            default: break;
        }
        DrawText(fx, rx + 330, ry, 12, c);
        ry += 20;
    }

    DrawText("Saldo: $5,200", 20, sh - 60, 14, GOLD);
}

// ============================================================
// DRAW: DETALLE
// ============================================================
static void DrawDetail(const Car *playerCar) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();
    int cx = sw / 2;

    const Part* part = GetPartById(selectedPartId);
    if (part == NULL) {
        DrawText("ERROR: Pieza no encontrada", cx - 100, sh/2, 18, RED);
        return;
    }

    int pw = 500, ph = 350, px = (sw - pw) / 2, py = 60;
    DrawRectangle(px, py, pw, ph, Fade(BLACK, 0.80f));
    DrawRectangleLines(px, py, pw, ph, RED);

    int dx = px + 20, dy = py + 16;
    DrawText(part->name, dx, dy, 22, GOLD); dy += 28;
    DrawText(TextFormat("Precio: $%.0f", part->price), dx, dy, 15, LIGHTGRAY); dy += 20;
    DrawText(TextFormat("Peso: %+.0f kg", part->weight), dx, dy, 14, (part->weight > 0) ? RED : GREEN); dy += 24;

    DrawText("EFECTOS:", dx, dy, 13, GOLD); dy += 18;

    if (part->accelMultiplier != 1.0f) {
        int pct = (int)((part->accelMultiplier - 1.0f) * 100);
        DrawText(TextFormat("Aceleracion: %+d%%", pct), dx + 10, dy, 13, pct >= 0 ? GREEN : RED); dy += 16;
    }
    if (part->maxSpeedMultiplier != 1.0f) {
        int pct = (int)((part->maxSpeedMultiplier - 1.0f) * 100);
        DrawText(TextFormat("Velocidad Max: %+d%%", pct), dx + 10, dy, 13, pct >= 0 ? GREEN : RED); dy += 16;
    }
    if (part->brakingMultiplier != 1.0f) {
        int pct = (int)((part->brakingMultiplier - 1.0f) * 100);
        DrawText(TextFormat("Frenado: %+d%%", pct), dx + 10, dy, 13, pct >= 0 ? GREEN : RED); dy += 16;
    }
    if (part->handlingMultiplier != 1.0f) {
        int pct = (int)((part->handlingMultiplier - 1.0f) * 100);
        DrawText(TextFormat("Manejo: %+d%%", pct), dx + 10, dy, 13, pct >= 0 ? GREEN : RED); dy += 16;
    }
    if (part->gripMultiplier != 1.0f) {
        int pct = (int)((part->gripMultiplier - 1.0f) * 100);
        DrawText(TextFormat("Agarre: %+d%%", pct), dx + 10, dy, 13, pct >= 0 ? GREEN : RED); dy += 16;
    }
    if (part->turboLag > 0.0f) {
        DrawText(TextFormat("Turbo Lag: %.2fs", part->turboLag), dx + 10, dy, 13, RED); dy += 16;
    }
    if (part->nitroDuration > 0.0f) {
        DrawText(TextFormat("Nitro Duracion: %.1fs", part->nitroDuration), dx + 10, dy, 13, LIME); dy += 16;
    }

    dy += 10;
    DrawText(part->description, dx, dy, 11, Fade(WHITE, 0.75f));

    int equippedId = GetInstalledPartId(playerCar->tuning, selectedCategory);
    int btnY = py + ph - 32;
    if (equippedId == selectedPartId) {
        DrawText("[YA EQUIPADA] - Presiona ENTER para volver", dx, btnY, 13, GOLD);
    } else if (part->price == 0) {
        DrawText("[ENTER] Equipar (gratis)    [ESC] Volver", dx, btnY, 13, LIME);
    } else {
        DrawText("[ENTER] Comprar y equipar    [ESC] Volver", dx, btnY, 13, LIME);
    }
}

// ============================================================
// DRAW: CONFIRMACIÓN
// ============================================================
static void DrawConfirm(void) {
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.7f));

    int bw = 380, bh = 220;
    int bx = (sw - bw) / 2, by = (sh - bh) / 2;

    DrawRectangle(bx, by, bw, bh, (Color){25, 25, 35, 255});
    DrawRectangleLines(bx, by, bw, bh, RED);

    const Part* part = GetPartById(selectedPartId);
    if (part == NULL) return;

    int cx = bx + 18, cy = by + 16;
    DrawText("CONFIRMAR COMPRA", cx, cy, 18, GOLD); cy += 28;
    DrawText(part->name, cx, cy, 15, RAYWHITE); cy += 22;
    DrawText(TextFormat("Precio: $%.0f", part->price), cx, cy, 14, LIGHTGRAY); cy += 20;
    DrawText(TextFormat("Tu saldo: $5,200"), cx, cy, 14, LIGHTGRAY); cy += 18;
    DrawText(TextFormat("Saldo final: $%.0f", 5200.0f - part->price), cx, cy, 14,
             (5200.0f - part->price >= 0) ? GREEN : RED); cy += 24;
    DrawText("[ENTER] CONFIRMAR    [ESC] CANCELAR", cx, cy, 13, LIME);
}

// ============================================================
// DRAW PRINCIPAL
// ============================================================
void DrawTuningMenu(const Car *playerCar) {
    UIDrawOptionsBackground();

    const char* cintaText = ">>> TUNING >>> ";
    float time = (float)GetTime();
    int textW = MeasureText(cintaText, 20);
    float offset = fmodf(time * 80.0f, textW);

    DrawRectangle(0, 6, GetScreenWidth(), 26, RED);
    for (float x = -textW + offset; x < GetScreenWidth() + textW; x += textW) {
        DrawText(cintaText, (int)x, 10, 20, BLACK);
    }

    switch (currentScreen) {
        case SCREEN_HOME:       DrawHome(playerCar); break;
        case SCREEN_CATEGORIES: DrawCategories(playerCar); break;
        case SCREEN_PARTS_LIST: DrawPartsList(playerCar); break;
        case SCREEN_DETAIL:     DrawDetail(playerCar); break;
    }

    if (showConfirm) DrawConfirm();

    UIDrawFooter("[↑/↓] Navegar    [ENTER] Aceptar    [ESC] Volver");
}
