#include "tuning.h"
#include "parts.h"
#include "cJSON.h"
#include "raylib.h"
#include "raymath.h"
#include <string.h>
#include <stdio.h>
#include <math.h>

static TuningPreset presets[MAX_PRESETS];
static int presetCount = 0;
static char currentCarName[64] = "";

void InitTuningSystem(void) {
    presetCount = 0;
    memset(presets, 0, sizeof(presets));
    memset(currentCarName, 0, sizeof(currentCarName));
    TraceLog(LOG_INFO, "InitTuningSystem: Sistema de tuning inicializado");
}

void CloseTuningSystem(void) {
    TraceLog(LOG_INFO, "CloseTuningSystem: Sistema de tuning cerrado");
}

void InitCarTuning(CarTuning* tuning) {
    memset(tuning, 0, sizeof(CarTuning));
    tuning->nitroRemaining = 100.0f;
    tuning->nitroActive = false;
    tuning->currentPreset = -1;
    
    tuning->enginePartId = 0;
    tuning->turboPartId = 0;
    tuning->transmissionPartId = 0;
    tuning->suspensionPartId = 0;
    tuning->tiresPartId = 0;
    tuning->brakesPartId = 0;
    tuning->ecuPartId = 0;
    tuning->nitroSystemId = 0;
    
    tuning->wear.engineWear = 0.0f;
    tuning->wear.turboWear = 0.0f;
    tuning->wear.transmissionWear = 0.0f;
    tuning->wear.suspensionWear = 0.0f;
    tuning->wear.tiresWear = 0.0f;
    tuning->wear.brakesWear = 0.0f;
    tuning->wear.ecuWear = 0.0f;
    tuning->wear.nitroWear = 0.0f;
}

void ApplyTuningToCar(Car* car, const CarTuning* tuning) {
    if (car == NULL || tuning == NULL) return;
    
    float totalAccelMult = 1.0f;
    float totalSpeedMult = 1.0f;
    float totalGripMult = 1.0f;
    float totalBrakeMult = 1.0f;
    float totalHandlingMult = 1.0f;
    float totalWeightAdd = 0.0f;
    
    int partIds[] = {
        tuning->enginePartId, tuning->turboPartId,
        tuning->transmissionPartId, tuning->suspensionPartId,
        tuning->tiresPartId, tuning->brakesPartId,
        tuning->ecuPartId, tuning->nitroSystemId
    };
    
    for (int i = 0; i < 8; i++) {
        if (partIds[i] > 0) {
            const Part* part = GetPartById(partIds[i]);
            if (part != NULL) {
                totalAccelMult *= part->accelMultiplier;
                totalSpeedMult *= part->maxSpeedMultiplier;
                totalGripMult *= part->gripMultiplier;
                totalBrakeMult *= part->brakingMultiplier;
                totalHandlingMult *= part->handlingMultiplier;
                totalWeightAdd += part->weight;
            }
        }
    }
    
    // Penalización por desgaste promedio
    float wearPenalty = 1.0f;
    float avgWear = (tuning->wear.engineWear + tuning->wear.turboWear +
                     tuning->wear.transmissionWear + tuning->wear.suspensionWear +
                     tuning->wear.tiresWear + tuning->wear.brakesWear +
                     tuning->wear.ecuWear + tuning->wear.nitroWear) / 8.0f;
    
    if (avgWear > 0.5f) wearPenalty -= (avgWear - 0.5f) * 0.5f;
    if (wearPenalty < 0.5f) wearPenalty = 0.5f;
    
    car->acceleration *= totalAccelMult * wearPenalty;
    car->maxSpeed *= totalSpeedMult * wearPenalty;
    car->friction *= totalGripMult * wearPenalty;
    car->braking *= totalBrakeMult * wearPenalty;  // CORREGIDO: era brakeForce
    car->turnSpeed *= totalHandlingMult * wearPenalty;
    car->weight += totalWeightAdd;
    
    // Bonus de velocidad máxima por nitro (solo si está instalado)
    if (tuning->nitroSystemId > 0) {
        const Part* nitroPart = GetPartById(tuning->nitroSystemId);
        if (nitroPart != NULL) {
            car->maxSpeed *= (1.0f + (nitroPart->nitroBoost - 1.0f) * 0.1f);
        }
    }
    
    TraceLog(LOG_INFO, "ApplyTuningToCar: Peso final %.1fkg, Acel x%.2f, Grip x%.2f",
             car->weight, totalAccelMult * wearPenalty, totalGripMult * wearPenalty);
}

void UpdateTuningWear(CarTuning* tuning, const Car* car, float dt) {
    if (tuning == NULL || car == NULL) return;
    
    const float RPM_THRESHOLD = 0.85f;
    const float SLIP_THRESHOLD = 15.0f;
    const float SPEED_THRESHOLD = 20.0f;
    const float BASE_WEAR_RATE = 0.0001f;
    
    // Motor: daño por altas RPM
    if (car->rpm > car->maxRpm * RPM_THRESHOLD) {
        float rpmFactor = (car->rpm - car->maxRpm * RPM_THRESHOLD) / (car->maxRpm * (1.0f - RPM_THRESHOLD));
        tuning->wear.engineWear += BASE_WEAR_RATE * rpmFactor * dt;
    }
    
    // Turbo: daño cuando está en boost
    if (tuning->turboPartId > 0 && car->rpm > car->maxRpm * 0.7f) {
        const Part* turbo = GetPartById(tuning->turboPartId);
        if (turbo != NULL) {
            tuning->wear.turboWear += BASE_WEAR_RATE * turbo->degradationRate * dt;
        }
    }
    
    // Neumáticos: daño por drifts (alto slip angle)
    if (fabsf(car->visualSlipAngle) > SLIP_THRESHOLD) {
        float slipFactor = (fabsf(car->visualSlipAngle) - SLIP_THRESHOLD) / 30.0f;
        tuning->wear.tiresWear += BASE_WEAR_RATE * 3.0f * slipFactor * dt;
    }
    
    // Neumáticos: daño por velocidad
    tuning->wear.tiresWear += BASE_WEAR_RATE * 0.5f * (car->speed / car->maxSpeed) * dt;
    
    // Frenos: daño por uso a alta velocidad
    if (car->speed > SPEED_THRESHOLD) {
        tuning->wear.brakesWear += BASE_WEAR_RATE * (car->speed / car->maxSpeed) * dt;
    }
    
    // Desgaste pasivo de otros componentes
    tuning->wear.suspensionWear += BASE_WEAR_RATE * 0.3f * dt;
    tuning->wear.transmissionWear += BASE_WEAR_RATE * 0.2f * dt;
    tuning->wear.ecuWear += BASE_WEAR_RATE * 0.1f * dt;
    
    // Nitro: daño cuando está activo
    if (tuning->nitroActive && tuning->nitroSystemId > 0) {
        const Part* nitro = GetPartById(tuning->nitroSystemId);
        if (nitro != NULL) {
            tuning->wear.nitroWear += BASE_WEAR_RATE * nitro->degradationRate * 2.0f * dt;
        }
    }
    
    // Factor de peso: coches pesados desgastan más neumáticos/frenos/suspensión
    float weightFactor = car->weight / 1200.0f;
    tuning->wear.tiresWear *= weightFactor;
    tuning->wear.brakesWear *= weightFactor;
    tuning->wear.suspensionWear *= weightFactor;
    
    // Clamp todos los valores de desgaste entre 0.0 y 1.0
    tuning->wear.engineWear = Clamp(tuning->wear.engineWear, 0.0f, 1.0f);
    tuning->wear.turboWear = Clamp(tuning->wear.turboWear, 0.0f, 1.0f);
    tuning->wear.transmissionWear = Clamp(tuning->wear.transmissionWear, 0.0f, 1.0f);
    tuning->wear.suspensionWear = Clamp(tuning->wear.suspensionWear, 0.0f, 1.0f);
    tuning->wear.tiresWear = Clamp(tuning->wear.tiresWear, 0.0f, 1.0f);
    tuning->wear.brakesWear = Clamp(tuning->wear.brakesWear, 0.0f, 1.0f);
    tuning->wear.ecuWear = Clamp(tuning->wear.ecuWear, 0.0f, 1.0f);
    tuning->wear.nitroWear = Clamp(tuning->wear.nitroWear, 0.0f, 1.0f);
}

void SetPartInstalled(CarTuning* tuning, PartCategory category, int partId) {
    if (tuning == NULL) return;
    
    switch (category) {
        case PART_CATEGORY_ENGINE: tuning->enginePartId = partId; break;
        case PART_CATEGORY_TURBO: tuning->turboPartId = partId; break;
        case PART_CATEGORY_TRANSMISSION: tuning->transmissionPartId = partId; break;
        case PART_CATEGORY_SUSPENSION: tuning->suspensionPartId = partId; break;
        case PART_CATEGORY_TIRES: tuning->tiresPartId = partId; break;
        case PART_CATEGORY_BRAKES: tuning->brakesPartId = partId; break;
        case PART_CATEGORY_ECU: tuning->ecuPartId = partId; break;
        case PART_CATEGORY_NITRO: tuning->nitroSystemId = partId; break;
        default: break;
    }
}

int GetInstalledPartId(const CarTuning* tuning, PartCategory category) {
    if (tuning == NULL) return 0;
    
    switch (category) {
        case PART_CATEGORY_ENGINE: return tuning->enginePartId;
        case PART_CATEGORY_TURBO: return tuning->turboPartId;
        case PART_CATEGORY_TRANSMISSION: return tuning->transmissionPartId;
        case PART_CATEGORY_SUSPENSION: return tuning->suspensionPartId;
        case PART_CATEGORY_TIRES: return tuning->tiresPartId;
        case PART_CATEGORY_BRAKES: return tuning->brakesPartId;
        case PART_CATEGORY_ECU: return tuning->ecuPartId;
        case PART_CATEGORY_NITRO: return tuning->nitroSystemId;
        default: return 0;
    }
}

// CORREGIDO: Guardado manual sin cJSON_Print (tu cJSON es minimalista)
void SaveCarTuning(const CarTuning* tuning, const char* carName) {
    if (tuning == NULL || carName == NULL) return;
    
    char filename[256];
    snprintf(filename, sizeof(filename), "assets/data/tuning/%s_tuning.json", carName);
    
    // Construir JSON manualmente con snprintf
    char jsonBuffer[2048];
    snprintf(jsonBuffer, sizeof(jsonBuffer),
        "{\n"
        "    \"enginePartId\": %d,\n"
        "    \"turboPartId\": %d,\n"
        "    \"transmissionPartId\": %d,\n"
        "    \"suspensionPartId\": %d,\n"
        "    \"tiresPartId\": %d,\n"
        "    \"brakesPartId\": %d,\n"
        "    \"ecuPartId\": %d,\n"
        "    \"nitroSystemId\": %d,\n"
        "    \"wear\": {\n"
        "        \"engineWear\": %.4f,\n"
        "        \"turboWear\": %.4f,\n"
        "        \"transmissionWear\": %.4f,\n"
        "        \"suspensionWear\": %.4f,\n"
        "        \"tiresWear\": %.4f,\n"
        "        \"brakesWear\": %.4f,\n"
        "        \"ecuWear\": %.4f,\n"
        "        \"nitroWear\": %.4f\n"
        "    },\n"
        "    \"currentPreset\": %d\n"
        "}\n",
        tuning->enginePartId, tuning->turboPartId,
        tuning->transmissionPartId, tuning->suspensionPartId,
        tuning->tiresPartId, tuning->brakesPartId,
        tuning->ecuPartId, tuning->nitroSystemId,
        tuning->wear.engineWear, tuning->wear.turboWear,
        tuning->wear.transmissionWear, tuning->wear.suspensionWear,
        tuning->wear.tiresWear, tuning->wear.brakesWear,
        tuning->wear.ecuWear, tuning->wear.nitroWear,
        tuning->currentPreset
    );
    
    SaveFileText(filename, jsonBuffer);
    TraceLog(LOG_INFO, "SaveCarTuning: Guardado en %s", filename);
}

bool LoadCarTuning(CarTuning* tuning, const char* carName) {
    if (tuning == NULL || carName == NULL) return false;
    
    InitCarTuning(tuning);
    
    char filename[256];
    snprintf(filename, sizeof(filename), "assets/data/tuning/%s_tuning.json", carName);
    
    char* fileText = LoadFileText(filename);
    if (fileText == NULL) {
        TraceLog(LOG_WARNING, "LoadCarTuning: No se encontro %s, usando tuning por defecto", filename);
        return false;
    }
    
    cJSON* json = cJSON_Parse(fileText);
    if (json == NULL) {
        TraceLog(LOG_WARNING, "LoadCarTuning: JSON invalido en %s", filename);
        UnloadFileText(fileText);
        return false;
    }
    
    cJSON* item;
    if ((item = cJSON_GetObjectItem(json, "enginePartId"))) tuning->enginePartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "turboPartId"))) tuning->turboPartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "transmissionPartId"))) tuning->transmissionPartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "suspensionPartId"))) tuning->suspensionPartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "tiresPartId"))) tuning->tiresPartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "brakesPartId"))) tuning->brakesPartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "ecuPartId"))) tuning->ecuPartId = item->valueint;
    if ((item = cJSON_GetObjectItem(json, "nitroSystemId"))) tuning->nitroSystemId = item->valueint;
    
    cJSON* wearObj = cJSON_GetObjectItem(json, "wear");
    if (wearObj != NULL) {
        if ((item = cJSON_GetObjectItem(wearObj, "engineWear"))) tuning->wear.engineWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "turboWear"))) tuning->wear.turboWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "transmissionWear"))) tuning->wear.transmissionWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "suspensionWear"))) tuning->wear.suspensionWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "tiresWear"))) tuning->wear.tiresWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "brakesWear"))) tuning->wear.brakesWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "ecuWear"))) tuning->wear.ecuWear = (float)item->valuedouble;
        if ((item = cJSON_GetObjectItem(wearObj, "nitroWear"))) tuning->wear.nitroWear = (float)item->valuedouble;
    }
    
    if ((item = cJSON_GetObjectItem(json, "currentPreset"))) tuning->currentPreset = item->valueint;
    
    cJSON_Delete(json);
    UnloadFileText(fileText);
    
    TextCopy(currentCarName, carName);
    
    TraceLog(LOG_INFO, "LoadCarTuning: Cargado desde %s", filename);
    return true;
}

void SavePreset(const CarTuning* tuning, int presetIndex, const char* presetName) {
    if (tuning == NULL || presetIndex < 0 || presetIndex >= MAX_PRESETS) return;
    
    presets[presetIndex].enginePartId = tuning->enginePartId;
    presets[presetIndex].turboPartId = tuning->turboPartId;
    presets[presetIndex].transmissionPartId = tuning->transmissionPartId;
    presets[presetIndex].suspensionPartId = tuning->suspensionPartId;
    presets[presetIndex].tiresPartId = tuning->tiresPartId;
    presets[presetIndex].brakesPartId = tuning->brakesPartId;
    presets[presetIndex].ecuPartId = tuning->ecuPartId;
    presets[presetIndex].nitroSystemId = tuning->nitroSystemId;
    
    if (presetName != NULL) {
        TextCopy(presets[presetIndex].name, presetName);
    } else {
        snprintf(presets[presetIndex].name, sizeof(presets[presetIndex].name), "Preset %d", presetIndex + 1);
    }
    
    if (presetIndex >= presetCount) presetCount = presetIndex + 1;
    TraceLog(LOG_INFO, "SavePreset: Guardado preset %d como '%s'", presetIndex, presets[presetIndex].name);
}

void LoadPreset(CarTuning* tuning, int presetIndex) {
    if (tuning == NULL || presetIndex < 0 || presetIndex >= presetCount) return;
    
    tuning->enginePartId = presets[presetIndex].enginePartId;
    tuning->turboPartId = presets[presetIndex].turboPartId;
    tuning->transmissionPartId = presets[presetIndex].transmissionPartId;
    tuning->suspensionPartId = presets[presetIndex].suspensionPartId;
    tuning->tiresPartId = presets[presetIndex].tiresPartId;
    tuning->brakesPartId = presets[presetIndex].brakesPartId;
    tuning->ecuPartId = presets[presetIndex].ecuPartId;
    tuning->nitroSystemId = presets[presetIndex].nitroSystemId;
    
    tuning->currentPreset = presetIndex;
    TraceLog(LOG_INFO, "LoadPreset: Cargado preset %d '%s'", presetIndex, presets[presetIndex].name);
}

int GetPresetCount(const char* carName) {
    return presetCount;
}

float GetTotalPartsWeight(const CarTuning* tuning) {
    if (tuning == NULL) return 0.0f;
    
    float totalWeight = 0.0f;
    int partIds[] = {
        tuning->enginePartId, tuning->turboPartId,
        tuning->transmissionPartId, tuning->suspensionPartId,
        tuning->tiresPartId, tuning->brakesPartId,
        tuning->ecuPartId, tuning->nitroSystemId
    };
    
    for (int i = 0; i < 8; i++) {
        if (partIds[i] > 0) {
            const Part* part = GetPartById(partIds[i]);
            if (part != NULL) totalWeight += part->weight;
        }
    }
    return totalWeight;
}

float GetTotalPartsCost(const CarTuning* tuning) {
    if (tuning == NULL) return 0.0f;
    
    float totalCost = 0.0f;
    int partIds[] = {
        tuning->enginePartId, tuning->turboPartId,
        tuning->transmissionPartId, tuning->suspensionPartId,
        tuning->tiresPartId, tuning->brakesPartId,
        tuning->ecuPartId, tuning->nitroSystemId
    };
    
    for (int i = 0; i < 8; i++) {
        if (partIds[i] > 0) {
            const Part* part = GetPartById(partIds[i]);
            if (part != NULL) totalCost += part->price;
        }
    }
    return totalCost;
}

void RepairPart(CarTuning* tuning, PartCategory category, bool fullRepair) {
    if (tuning == NULL) return;
    
    float* wearPtr = NULL;
    switch (category) {
        case PART_CATEGORY_ENGINE: wearPtr = &tuning->wear.engineWear; break;
        case PART_CATEGORY_TURBO: wearPtr = &tuning->wear.turboWear; break;
        case PART_CATEGORY_TRANSMISSION: wearPtr = &tuning->wear.transmissionWear; break;
        case PART_CATEGORY_SUSPENSION: wearPtr = &tuning->wear.suspensionWear; break;
        case PART_CATEGORY_TIRES: wearPtr = &tuning->wear.tiresWear; break;
        case PART_CATEGORY_BRAKES: wearPtr = &tuning->wear.brakesWear; break;
        case PART_CATEGORY_ECU: wearPtr = &tuning->wear.ecuWear; break;
        case PART_CATEGORY_NITRO: wearPtr = &tuning->wear.nitroWear; break;
        default: return;
    }
    
    if (wearPtr != NULL) {
        *wearPtr = fullRepair ? 0.0f : 0.5f;
        TraceLog(LOG_INFO, "RepairPart: %s reparado al %.0f%%",
                 GetPartCategoryName(category), (1.0f - *wearPtr) * 100.0f);
    }
}

float GetPartWear(const CarTuning* tuning, PartCategory category) {
    if (tuning == NULL) return 0.0f;
    
    switch (category) {
        case PART_CATEGORY_ENGINE: return tuning->wear.engineWear;
        case PART_CATEGORY_TURBO: return tuning->wear.turboWear;
        case PART_CATEGORY_TRANSMISSION: return tuning->wear.transmissionWear;
        case PART_CATEGORY_SUSPENSION: return tuning->wear.suspensionWear;
        case PART_CATEGORY_TIRES: return tuning->wear.tiresWear;
        case PART_CATEGORY_BRAKES: return tuning->wear.brakesWear;
        case PART_CATEGORY_ECU: return tuning->wear.ecuWear;
        case PART_CATEGORY_NITRO: return tuning->wear.nitroWear;
        default: return 0.0f;
    }
}

void UseNitro(CarTuning* tuning, float dt) {
    if (tuning == NULL || tuning->nitroSystemId <= 0) return;
    
    const Part* nitroPart = GetPartById(tuning->nitroSystemId);
    if (nitroPart == NULL || nitroPart->nitroDuration <= 0.0f) return;
    
    if (tuning->nitroRemaining > 0.0f) {
        tuning->nitroActive = true;
        tuning->nitroRemaining -= (100.0f / nitroPart->nitroDuration) * dt;
        if (tuning->nitroRemaining < 0.0f) {
            tuning->nitroRemaining = 0.0f;
            tuning->nitroActive = false;
        }
    } else {
        tuning->nitroActive = false;
    }
}

void ResetNitro(CarTuning* tuning) {
    if (tuning == NULL) return;
    tuning->nitroRemaining = 100.0f;
    tuning->nitroActive = false;
}
