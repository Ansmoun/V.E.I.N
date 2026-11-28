#include "parts.h"
#include "cJSON.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>

static Part partsDatabase[MAX_PARTS];
static int partsCount = 0;

static const char* categoryNames[PART_CATEGORY_COUNT] = {
    "MOTOR", "TURBO", "TRANSMISION", "SUSPENSION",
    "NEUMATICOS", "FRENOS", "ECU", "NITRO"
};

static PartCategory ParseCategoryString(const char* str) {
    if (strcmp(str, "ENGINE") == 0) return PART_CATEGORY_ENGINE;
    if (strcmp(str, "TURBO") == 0) return PART_CATEGORY_TURBO;
    if (strcmp(str, "TRANSMISSION") == 0) return PART_CATEGORY_TRANSMISSION;
    if (strcmp(str, "SUSPENSION") == 0) return PART_CATEGORY_SUSPENSION;
    if (strcmp(str, "TIRES") == 0) return PART_CATEGORY_TIRES;
    if (strcmp(str, "BRAKES") == 0) return PART_CATEGORY_BRAKES;
    if (strcmp(str, "ECU") == 0) return PART_CATEGORY_ECU;
    if (strcmp(str, "NITRO") == 0) return PART_CATEGORY_NITRO;
    return PART_CATEGORY_ENGINE;
}

static void ParsePartFromJSON(cJSON* json, Part* part) {
    cJSON* item;
    
    if ((item = cJSON_GetObjectItem(json, "id"))) part->id = item->valueint;
    
    if ((item = cJSON_GetObjectItem(json, "name"))) {
        if (cJSON_IsString(item)) TextCopy(part->name, item->valuestring);
    }
    
    if ((item = cJSON_GetObjectItem(json, "category"))) {
        if (cJSON_IsString(item)) part->category = ParseCategoryString(item->valuestring);
    }
    
    if ((item = cJSON_GetObjectItem(json, "price"))) part->price = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "weight"))) part->weight = (float)item->valuedouble;
    
    part->accelMultiplier = 1.0f;
    part->maxSpeedMultiplier = 1.0f;
    part->gripMultiplier = 1.0f;
    part->brakingMultiplier = 1.0f;
    part->handlingMultiplier = 1.0f;
    part->weightMultiplier = 1.0f;
    
    if ((item = cJSON_GetObjectItem(json, "accelMultiplier"))) part->accelMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "maxSpeedMultiplier"))) part->maxSpeedMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "gripMultiplier"))) part->gripMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "brakingMultiplier"))) part->brakingMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "handlingMultiplier"))) part->handlingMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "weightMultiplier"))) part->weightMultiplier = (float)item->valuedouble;
    
    part->degradationRate = 1.0f;
    part->turboLag = 0.0f;
    part->nitroDuration = 0.0f;
    part->nitroBoost = 1.0f;
    
    if ((item = cJSON_GetObjectItem(json, "degradationRate"))) part->degradationRate = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "turboLag"))) part->turboLag = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "nitroDuration"))) part->nitroDuration = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "nitroBoost"))) part->nitroBoost = (float)item->valuedouble;
    
    if ((item = cJSON_GetObjectItem(json, "description"))) {
        if (cJSON_IsString(item)) TextCopy(part->description, item->valuestring);
    } else {
        TextCopy(part->description, "Sin descripcion");
    }
    
    part->owned = false;
}

// Función auxiliar para cargar un archivo de categoría específico
static void LoadCategoryFile(const char* filename) {
    char* fileText = LoadFileText(filename);
    if (fileText == NULL) {
        TraceLog(LOG_WARNING, "LoadCategoryFile: No se pudo cargar %s", filename);
        return;
    }
    
    cJSON* json = cJSON_Parse(fileText);
    if (json == NULL) {
        TraceLog(LOG_WARNING, "LoadCategoryFile: JSON invalido en %s", filename);
        UnloadFileText(fileText);
        return;
    }
    
    cJSON* partsArray = cJSON_GetObjectItem(json, "parts");
    if (partsArray == NULL || !cJSON_IsArray(partsArray)) {
        TraceLog(LOG_WARNING, "LoadCategoryFile: No se encontro array 'parts' en %s", filename);
        cJSON_Delete(json);
        UnloadFileText(fileText);
        return;
    }
    
    int arraySize = cJSON_GetArraySize(partsArray);
    int loadedCount = 0;
    
    for (int i = 0; i < arraySize && partsCount < MAX_PARTS; i++) {
        cJSON* partJson = cJSON_GetArrayItem(partsArray, i);
        if (partJson != NULL) {
            ParsePartFromJSON(partJson, &partsDatabase[partsCount]);
            partsCount++;
            loadedCount++;
        }
    }
    
    cJSON_Delete(json);
    UnloadFileText(fileText);
    
    TraceLog(LOG_INFO, "LoadCategoryFile: %d piezas cargadas desde %s", loadedCount, filename);
}

void InitPartsSystem(void) {
    partsCount = 0;
    memset(partsDatabase, 0, sizeof(partsDatabase));
    
    // Cargar cada archivo de categoría por separado
    LoadCategoryFile("assets/data/parts/engines.json");
    LoadCategoryFile("assets/data/parts/turbos.json");
    LoadCategoryFile("assets/data/parts/transmissions.json");
    LoadCategoryFile("assets/data/parts/suspensions.json");
    LoadCategoryFile("assets/data/parts/tires.json");
    LoadCategoryFile("assets/data/parts/brakes.json");
    LoadCategoryFile("assets/data/parts/ecus.json");
    LoadCategoryFile("assets/data/parts/nitros.json");
    
    TraceLog(LOG_INFO, "InitPartsSystem: Total de %d piezas cargadas", partsCount);
}

void ClosePartsSystem(void) {}

const Part* GetPartById(int id) {
    for (int i = 0; i < partsCount; i++) {
        if (partsDatabase[i].id == id) return &partsDatabase[i];
    }
    return NULL;
}

int GetPartsByCategory(PartCategory category, const Part** outArray, int maxSize) {
    int count = 0;
    for (int i = 0; i < partsCount && count < maxSize; i++) {
        if (partsDatabase[i].category == category) {
            outArray[count] = &partsDatabase[i];
            count++;
        }
    }
    return count;
}

int GetTotalPartsCount(void) { return partsCount; }

const char* GetPartCategoryName(PartCategory category) {
    if (category >= 0 && category < PART_CATEGORY_COUNT) return categoryNames[category];
    return "DESCONOCIDO";
}

void PrintAllParts(void) {
    TraceLog(LOG_INFO, "=== BASE DE DATOS DE PIEZAS ===");
    for (int i = 0; i < partsCount; i++) {
        TraceLog(LOG_INFO, "[%d] %s (%s) - $%.0f - %.1fkg",
                 partsDatabase[i].id, partsDatabase[i].name,
                 categoryNames[partsDatabase[i].category],
                 partsDatabase[i].price, partsDatabase[i].weight);
    }
}
