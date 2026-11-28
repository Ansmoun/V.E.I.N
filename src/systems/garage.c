#include "garage.h"
#include "raylib.h"
#include "cJSON.h"
#include "input.h"
#include "tuning.h"
#include "parts.h"
#include "ui_core.h"
#include <math.h>
#include <string.h>
#include <stdio.h>

#define MAX_GARAGE_CARS 16
#define MAX_CAR_INFO 32

typedef struct {
    char filePath[256];
    char carName[64];
    char carId[64];
    Texture2D preview;
    bool hasPreview;
    float cachedMaxSpeed;
    float cachedAcceleration;
    float cachedBraking;
    float cachedTurnSpeed;
    float cachedWeight;
    int   cachedDriveType;
    bool  statsCached;
} GarageCar;

static GarageCar garageCars[MAX_GARAGE_CARS];
static int carCount = 0;
static int selectedCarIndex = 0;
static CarTuning playerTuning;
static CarInfo carInfoDB[MAX_CAR_INFO];
static int carInfoCount = 0;
static float scrollOffset = 0.0f;
static bool showingStock = true;
static bool showHistory = false;  // false = stats, true = historia
static int menuSelection = 0;
static int menuOptionCount = 4;

// ============================================================
// CARGA DE INFORMACIÓN DE COCHES
// ============================================================
static void LoadCarInfoDB(void) {
    carInfoCount = 0;
    memset(carInfoDB, 0, sizeof(carInfoDB));
    char *jsonText = LoadFileText("assets/data/cars_info.json");
    if (jsonText == NULL) return;
    cJSON *json = cJSON_Parse(jsonText);
    if (json == NULL) { UnloadFileText(jsonText); return; }
    cJSON *carsArray = cJSON_GetObjectItem(json, "cars");
    if (carsArray != NULL && cJSON_IsArray(carsArray)) {
        int count = cJSON_GetArraySize(carsArray);
        for (int i = 0; i < count && carInfoCount < MAX_CAR_INFO; i++) {
            cJSON *carJson = cJSON_GetArrayItem(carsArray, i);
            if (carJson == NULL) continue;
            cJSON *item;
            if ((item = cJSON_GetObjectItem(carJson, "id"))) TextCopy(carInfoDB[carInfoCount].id, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "displayName"))) TextCopy(carInfoDB[carInfoCount].displayName, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "year"))) carInfoDB[carInfoCount].year = item->valueint;
            if ((item = cJSON_GetObjectItem(carJson, "horsepower"))) carInfoDB[carInfoCount].horsepower = item->valueint;
            if ((item = cJSON_GetObjectItem(carJson, "description"))) TextCopy(carInfoDB[carInfoCount].description, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "quote"))) TextCopy(carInfoDB[carInfoCount].quote, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "championships"))) TextCopy(carInfoDB[carInfoCount].championships, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "engine"))) TextCopy(carInfoDB[carInfoCount].engine, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "transmission"))) TextCopy(carInfoDB[carInfoCount].transmission, item->valuestring);
            if ((item = cJSON_GetObjectItem(carJson, "weightDist"))) TextCopy(carInfoDB[carInfoCount].weightDist, item->valuestring);
            carInfoCount++;
        }
    }
    cJSON_Delete(json);
    UnloadFileText(jsonText);
}

const CarInfo* GetCarInfo(const char* carId) {
    for (int i = 0; i < carInfoCount; i++) if (strcmp(carInfoDB[i].id, carId) == 0) return &carInfoDB[i];
    return NULL;
}

// ============================================================
// INICIALIZACIÓN Y LIMPIEZA
// ============================================================
void InitGarage(void) {
    carCount = 0; selectedCarIndex = 0;
    scrollOffset = 0.0f; showingStock = true; showHistory = false;
    InitCarTuning(&playerTuning);
    LoadCarInfoDB();
    if (DirectoryExists("assets/data/cars")) {
        FilePathList files = LoadDirectoryFiles("assets/data/cars");
        for (unsigned int i = 0; i < files.count; i++) {
            if (!IsFileExtension(files.paths[i], ".json")) continue;
            if (strcmp(GetFileName(files.paths[i]), "base_car.json") == 0) continue;
            if (carCount >= MAX_GARAGE_CARS) break;
            int idx = carCount;
            memset(&garageCars[idx], 0, sizeof(GarageCar));
            if (files.paths[i] == NULL || files.paths[i][0] == '\0') continue;
            TextCopy(garageCars[idx].filePath, files.paths[i]);
            char *fileText = LoadFileText(files.paths[i]);
            if (fileText != NULL) {
                cJSON *json = cJSON_Parse(fileText);
                if (json != NULL) {
                    cJSON *idItem = cJSON_GetObjectItem(json, "id");
                    if (idItem != NULL && cJSON_IsString(idItem)) TextCopy(garageCars[idx].carId, idItem->valuestring);
                    cJSON *nameItem = cJSON_GetObjectItemCaseSensitive(json, "displayName");
                    if (nameItem != NULL && cJSON_IsString(nameItem)) TextCopy(garageCars[idx].carName, nameItem->valuestring);
                    else TextCopy(garageCars[idx].carName, GetFileNameWithoutExt(files.paths[i]));
                    cJSON_Delete(json);
                }
                UnloadFileText(fileText);
            }
            Car tempCar; InitCarFromJSON(&tempCar, files.paths[i]);
            garageCars[idx].cachedMaxSpeed = tempCar.maxSpeed;
            garageCars[idx].cachedAcceleration = tempCar.acceleration;
            garageCars[idx].cachedBraking = tempCar.braking;
            garageCars[idx].cachedTurnSpeed = tempCar.turnSpeed;
            garageCars[idx].cachedWeight = tempCar.weight;
            garageCars[idx].cachedDriveType = (int)tempCar.driveType;
            garageCars[idx].statsCached = true;
            const char* baseName = GetFileNameWithoutExt(files.paths[i]);
            char imgPath[512];
            snprintf(imgPath, sizeof(imgPath), "assets/data/cars/%s.png", baseName);
            if (FileExists(imgPath)) { garageCars[idx].preview = LoadTexture(imgPath); garageCars[idx].hasPreview = true; }
            else { snprintf(imgPath, sizeof(imgPath), "assets/data/cars/%s.jpg", baseName); if (FileExists(imgPath)) { garageCars[idx].preview = LoadTexture(imgPath); garageCars[idx].hasPreview = true; } }
            carCount++;
        }
        UnloadDirectoryFiles(files);
    }
    if (carCount == 0) { TextCopy(garageCars[0].filePath, "assets/data/cars/integra.json"); TextCopy(garageCars[0].carName, "Vehiculo Base"); carCount = 1; }
}

void CloseGarage(void) { for (int i = 0; i < carCount; i++) if (garageCars[i].hasPreview) UnloadTexture(garageCars[i].preview); }

const char* GetSelectedCarFile(void) { return garageCars[selectedCarIndex].filePath; }
const char* GetSelectedCarName(void) {
    const CarInfo* info = GetCarInfo(garageCars[selectedCarIndex].carId);
    return (info && info->displayName[0]) ? info->displayName : garageCars[selectedCarIndex].carName;
}
CarTuning* GetPlayerTuning(void) { return &playerTuning; }

// ============================================================
// UPDATE
// ============================================================
void UpdateGarageState(GameState *state, Car *playerCar) {
    if (IsKeyPressed(KEY_TAB)) { showHistory = !showHistory; scrollOffset = 0.0f; }

    // Navegación del menú de acciones (con flechas)
    if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) {
        menuSelection = (menuSelection + 1) % menuOptionCount;
    }
    if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) {
        menuSelection = (menuSelection - 1 + menuOptionCount) % menuOptionCount;
    }

    // Navegación entre STOCK/PROPIOS
    if (IsMenuLeftPressed()) {
        showingStock = !showingStock;
        selectedCarIndex = 0;
        scrollOffset = 0.0f;
    }
    if (IsMenuRightPressed()) {
        showingStock = !showingStock;
        selectedCarIndex = 0;
        scrollOffset = 0.0f;
    }

    // Navegación entre coches
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) {
        selectedCarIndex = (selectedCarIndex - 1 + carCount) % carCount;
        scrollOffset = 0.0f;
    }
    if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) {
        selectedCarIndex = (selectedCarIndex + 1) % carCount;
        scrollOffset = 0.0f;
    }

    // Acciones del menú
    if (IsMenuConfirmPressed()) {
        switch (menuSelection) {
            case 0: // Tunear
                if (playerCar->tuning == NULL) {
                    InitCarTuning(&playerTuning);
                    LoadCarTuning(&playerTuning, garageCars[selectedCarIndex].carName);
                    playerCar->tuning = &playerTuning;
                    ApplyTuningToCar(playerCar, &playerTuning);
                }
                *state = GAME_STATE_TUNING;
                return;
            case 1: // Probar en pista
                InitCarFromJSON(playerCar, garageCars[selectedCarIndex].filePath);
                LoadCarTuning(&playerTuning, garageCars[selectedCarIndex].carName);
                ResetNitro(&playerTuning);
                playerCar->tuning = &playerTuning;
                ApplyTuningToCar(playerCar, &playerTuning);
                *state = GAME_STATE_GAMEPLAY;
                return;
            case 2: // Favorito (placeholder)
                break;
            case 3: // Comparar (placeholder)
                break;
        }
    }

    if (IsGameplayExitPressed()) *state = GAME_STATE_MENU;
}

// ============================================================
// DRAW PRINCIPAL
// ============================================================
// ============================================================
// DIBUJO DE TEXTO CON SCROLL
// ============================================================
static void DrawTextClipped(const char* text, int x, int y, int maxWidth, int maxHeight, int fontSize, Color color, float* scroll) {
    if (!text || !text[0]) return;
    float s = UIGetScale();
    int fs = (int)(fontSize * s);
    int totalH = 0;
    const char* p = text; char word[128], line[256]; int lineLen = 0; line[0] = '\0';
    while (*p) {
        int wLen = 0;
        while (*p && *p != ' ' && wLen < 127) word[wLen++] = *p++;
        word[wLen] = '\0';
        if (*p == ' ') { word[wLen++] = ' '; word[wLen] = '\0'; p++; }
        char test[256]; snprintf(test, sizeof(test), "%s%s", line, word);
        if (MeasureText(test, fs) > maxWidth && lineLen > 0) { totalH += fs + 3; line[0] = '\0'; lineLen = 0; }
        strcat(line, word); lineLen += wLen;
    }
    if (lineLen > 0) totalH += fs + 3;
    if (totalH > maxHeight) { *scroll += 20.0f * GetFrameTime(); float ms = totalH - maxHeight + 20.0f; if (*scroll > ms) *scroll = -20.0f; }
    else *scroll = 0.0f;
    p = text; lineLen = 0; line[0] = '\0'; int drawY = y - (int)(*scroll);
    while (*p) {
        int wLen = 0;
        while (*p && *p != ' ' && wLen < 127) word[wLen++] = *p++;
        word[wLen] = '\0';
        if (*p == ' ') { word[wLen++] = ' '; word[wLen] = '\0'; p++; }
        char test[256]; snprintf(test, sizeof(test), "%s%s", line, word);
        if (MeasureText(test, fs) > maxWidth && lineLen > 0) {
            if (drawY + fs >= y && drawY <= y + maxHeight) DrawText(line, x, drawY, fs, color);
            drawY += fs + 3; line[0] = '\0'; lineLen = 0;
        }
        strcat(line, word); lineLen += wLen;
    }
    if (lineLen > 0 && drawY + fs >= y && drawY <= y + maxHeight) DrawText(line, x, drawY, fs, color);
}

void DrawGarageState(void) {
    UIDrawGarageBackground();
    float s = UIGetScale();
    int sw = GetScreenWidth(), sh = GetScreenHeight();
    float time = (float)GetTime();

    int leftW = (int)(sw * 0.35f);
    int leftX = (int)(sw * 0.03f);
    int rightX = leftX + leftW + (int)(sw * 0.02f);
    int rightW = sw - rightX - leftX;
    int contentY = (int)(44 * s);
    int contentH = sh - contentY - (int)(56 * s);
    
    // Espacio para la imagen (16:9)
    int imgAreaH = (int)(contentH * 0.55f);
    int menuY = contentY + imgAreaH + (int)(8 * s);
    int menuH = (int)(80 * s);
    int indicatorY = menuY + menuH + (int)(4 * s);
    int indicatorH = (int)(24 * s);
    int arrowsY = contentY + imgAreaH / 2 - (int)(18 * s);

    GarageCar* current = &garageCars[selectedCarIndex];
    const CarInfo* carInfo = GetCarInfo(current->carId);

    // ============================================================
    // PANEL IZQUIERDO
    // ============================================================
    // Imagen
    UIPanel imgPanel = { {leftX, contentY, leftW, imgAreaH}, Fade(BLACK, 0.55f), RED, 1.0f };
    UIDrawPanel(imgPanel);
    if (current->hasPreview) {
        float imgW = (float)current->preview.width, imgH = (float)current->preview.height;
        float scaleX = (float)(leftW - 20) / imgW;
        float scaleY = (float)(imgAreaH - 20) / imgH;
        float scale = (scaleX < scaleY) ? scaleX : scaleY;
        int dw = (int)(imgW * scale), dh = (int)(imgH * scale);
        DrawTextureEx(current->preview, (Vector2){leftX + (leftW - dw)/2, contentY + (imgAreaH - dh)/2}, 0.0f, scale, WHITE);
    } else {
        DrawText("[ SIN PREVIEW ]", leftX + leftW/2 - (int)(70*s), contentY + imgAreaH/2 - (int)(8*s), (int)(14*s), DARKGRAY);
    }

    // Menú de acciones (navegable con flechas)
UIPanel menuPanel = { {leftX, menuY, leftW, menuH}, Fade(BLACK, 0.55f), Fade(RED, 0.6f), 1.0f };
UIDrawPanel(menuPanel);
int mx = leftX + (int)(12*s), my = menuY + (int)(10*s);
int menuFont = (int)(13*s);
const char* menuLabels[] = {"Tunear", "Probar en pista", "Favorito", "Comparar"};
const char* menuKeys[] = {"[T]", "[ENTER]", "[F]", "[C]"};

for (int i = 0; i < menuOptionCount; i++) {
    if (i == menuSelection) {
        DrawRectangle(mx - 2, my - 1, leftW - (int)(8*s), (int)(17*s), Fade(RED, 0.25f));
        DrawText(">", mx, my, menuFont, GOLD);
    }
    Color mc = (i == menuSelection) ? RAYWHITE : LIGHTGRAY;
    DrawText(menuLabels[i], mx + (int)(14*s), my, menuFont, mc);
    DrawText(menuKeys[i], mx + leftW - (int)(70*s), my, (int)(10*s), Fade(GOLD, 0.6f));
    my += (int)(17*s);
}
    // Flechas
    if (carCount > 1) {
        int arrowOff = (int)(sinf(time * 4.0f) * 4.0f);
        DrawText("<", leftX - (int)(22*s) + arrowOff, arrowsY, (int)(30*s), GOLD);
        DrawText(">", leftX + leftW + (int)(2*s) - arrowOff, arrowsY, (int)(30*s), GOLD);
    }

    // ============================================================
    // PANEL DERECHO
    // ============================================================
    UIPanel rightPanel = { {rightX, contentY, rightW, contentH}, Fade(BLACK, 0.70f), RED, 1.0f };
    UIDrawPanel(rightPanel);
    int rx = rightX + (int)(14*s), ry = contentY + (int)(10*s);

    // Nombre + año
    const char* displayName = carInfo ? carInfo->displayName : current->carName;
    int year = carInfo ? carInfo->year : 0;
    DrawText(displayName, rx, ry, (int)(18*s), GOLD);
    DrawText(TextFormat("%d", year), rx + MeasureText(displayName, (int)(18*s)) + (int)(8*s), ry + (int)(2*s), (int)(14*s), LIGHTGRAY);

    // Specs rápidas
    ry += (int)(24*s);
    const char* driveStr = "RWD";
    if (current->statsCached) { if (current->cachedDriveType == 0) driveStr = "FWD"; else if (current->cachedDriveType == 2) driveStr = "AWD"; }
    int hp = carInfo ? carInfo->horsepower : 0;
    DrawText(TextFormat("%s  |  %d HP  |  %.0f kg  |  Max %.0f km/h", driveStr, hp, current->statsCached ? current->cachedWeight : 0.0f, current->statsCached ? current->cachedMaxSpeed * 3.6f : 0.0f),
             rx, ry, (int)(12*s), LIGHTGRAY);

    if (!showHistory) {
        // ============================================================
        // VISTA STATS
        // ============================================================
        ry += (int)(22*s);
        DrawLineEx((Vector2){rx, (float)ry}, (Vector2){rx + rightW - (int)(28*s), (float)ry}, 1.0f, Fade(RED, 0.4f));
        ry += (int)(8*s);
        DrawText("PIEZAS INSTALADAS", rx, ry, (int)(12*s), GOLD);
        ry += (int)(18*s);

        // Lista de piezas
        const char* catNames[] = {"Motor","Turbo","Transmision","Suspension","Neumaticos","Frenos","ECU","Nitro"};
        for (int i = 0; i < 8; i++) {
            int partId = GetInstalledPartId(&playerTuning, (PartCategory)i);
            const Part* part = GetPartById(partId);
            const char* partName = part ? part->name : "Stock";
            DrawText(TextFormat("%s: %s", catNames[i], partName), rx, ry, (int)(11*s), (partId > 0) ? GOLD : Fade(LIGHTGRAY, 0.6f));
            ry += (int)(15*s);
        }

        // Barras de stats
        ry += (int)(6*s);
        DrawLineEx((Vector2){rx, (float)ry}, (Vector2){rx + rightW - (int)(28*s), (float)ry}, 1.0f, Fade(RED, 0.4f));
        ry += (int)(8*s);
        DrawText("ESTADISTICAS", rx, ry, (int)(12*s), GOLD);
        ry += (int)(18*s);

        if (current->statsCached) {
            int barW = rightW - (int)(28*s), barH = (int)(7*s);
            float sp = current->cachedMaxSpeed / 55.0f, ac = current->cachedAcceleration / 12.0f;
            float br = current->cachedBraking / 12.0f, ha = current->cachedTurnSpeed / 4.0f;
            float we = 1.0f - (current->cachedWeight / 2000.0f);

            DrawText(TextFormat("VEL  %.0f km/h", current->cachedMaxSpeed * 3.6f), rx, ry, (int)(10*s), LIGHTGRAY);
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), barW - (int)(100*s), barH, Fade(WHITE, 0.1f));
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), (int)((barW - (int)(100*s)) * sp), barH, sp > 0.7f ? GREEN : (sp > 0.4f ? GOLD : RED));
            ry += (int)(16*s);

            DrawText(TextFormat("ACL  %.1f", current->cachedAcceleration), rx, ry, (int)(10*s), LIGHTGRAY);
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), barW - (int)(100*s), barH, Fade(WHITE, 0.1f));
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), (int)((barW - (int)(100*s)) * ac), barH, ac > 0.7f ? GREEN : (ac > 0.4f ? GOLD : RED));
            ry += (int)(16*s);

            DrawText(TextFormat("FRN  %.1f", current->cachedBraking), rx, ry, (int)(10*s), LIGHTGRAY);
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), barW - (int)(100*s), barH, Fade(WHITE, 0.1f));
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), (int)((barW - (int)(100*s)) * br), barH, br > 0.7f ? GREEN : (br > 0.4f ? GOLD : RED));
            ry += (int)(16*s);

            DrawText(TextFormat("MAN  %.1f", current->cachedTurnSpeed), rx, ry, (int)(10*s), LIGHTGRAY);
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), barW - (int)(100*s), barH, Fade(WHITE, 0.1f));
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), (int)((barW - (int)(100*s)) * ha), barH, ha > 0.7f ? GREEN : (ha > 0.4f ? GOLD : RED));
            ry += (int)(16*s);

            DrawText(TextFormat("LIG  %.0f kg", current->cachedWeight), rx, ry, (int)(10*s), LIGHTGRAY);
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), barW - (int)(100*s), barH, Fade(WHITE, 0.1f));
            DrawRectangle(rx + (int)(100*s), ry + (int)(4*s), (int)((barW - (int)(100*s)) * we), barH, we > 0.7f ? GREEN : (we > 0.4f ? GOLD : RED));
        }

        DrawText("[TAB] Ver historia", rightX + rightW - (int)(130*s), contentY + contentH - (int)(18*s), (int)(10*s), Fade(GRAY, 0.6f));
    } else {
        // ============================================================
        // VISTA HISTORIA
        // ============================================================
        ry += (int)(22*s);
        DrawLineEx((Vector2){rx, (float)ry}, (Vector2){rx + rightW - (int)(28*s), (float)ry}, 1.0f, Fade(RED, 0.4f));
        ry += (int)(8*s);
        DrawText("HISTORIA", rx, ry, (int)(12*s), GOLD);
        ry += (int)(18*s);

        const char* desc = carInfo ? carInfo->description : "Sin descripcion.";
        int textW = rightW - (int)(28*s);
        int textH = (int)(contentH * 0.45f);
        DrawTextClipped(desc, rx, ry, textW, textH, 13, Fade(WHITE, 0.8f), &scrollOffset);
        ry += textH + (int)(8*s);

        DrawLineEx((Vector2){rx, (float)ry}, (Vector2){rx + rightW - (int)(28*s), (float)ry}, 1.0f, Fade(RED, 0.4f));
        ry += (int)(8*s);
        DrawText("LOGROS", rx, ry, (int)(12*s), GOLD);
        ry += (int)(16*s);

        const char* champs = (carInfo && carInfo->championships[0]) ? carInfo->championships : "Sin logros registrados.";
// Reemplazar ". " por ".\n" para forzar saltos de línea entre campeonatos
char champsFormatted[512];
TextCopy(champsFormatted, champs);
for (int ci = 0; champsFormatted[ci]; ci++) {
    if (champsFormatted[ci] == '.' && champsFormatted[ci+1] == ' ') {
        champsFormatted[ci+1] = '\n';
    }
}
DrawTextClipped(champsFormatted, rx, ry, textW, (int)(contentH * 0.2f), 11, Fade(LIGHTGRAY, 0.7f), &scrollOffset);
        ry += (int)(contentH * 0.2f) + (int)(4*s);

        const char* quote = (carInfo && carInfo->quote[0]) ? carInfo->quote : "";
        if (quote[0]) {
            DrawLineEx((Vector2){rx, (float)ry}, (Vector2){rx + rightW - (int)(28*s), (float)ry}, 1.0f, Fade(RED, 0.3f));
            ry += (int)(4*s);
            DrawText(quote, rx, ry, (int)(11*s), Fade(GOLD, 0.85f));
        }

        DrawText("[TAB] Ver estadisticas", rightX + rightW - (int)(150*s), contentY + contentH - (int)(18*s), (int)(10*s), Fade(GRAY, 0.6f));
    }

    // Pie con texto deslizante contextual
const char* pieTexts[] = {
    "TUNEAR: Modifica piezas y mejora tu coche",
    "PROBAR EN PISTA: Sal a conducir con esta configuracion",
    "FAVORITO: Marca este coche como favorito",
    "COMPARAR: Compara stats con otro coche"
};
const char* pieText = pieTexts[menuSelection];
int pieFont = (int)(13*s);
int pieY = sh - (int)(30*s);
float pieOffset = fmodf(time * 60.0f, MeasureText(pieText, pieFont) + sw);

DrawRectangle(0, pieY - (int)(6*s), sw, (int)(30*s), Fade(BLACK, 0.8f));
DrawLine(0, pieY - (int)(6*s), sw, pieY - (int)(6*s), Fade(RED, 0.5f));

for (float px = -MeasureText(pieText, pieFont) + pieOffset; px < sw + MeasureText(pieText, pieFont); px += MeasureText(pieText, pieFont) + (int)(40*s)) {
    DrawText(pieText, (int)px, pieY, pieFont, Fade(GOLD, 0.8f));
}

// Indicador de navegación
DrawText(TextFormat("[%d/%d]", menuSelection+1, menuOptionCount), sw - (int)(50*s), pieY, (int)(10*s), Fade(GRAY, 0.5f));
}
