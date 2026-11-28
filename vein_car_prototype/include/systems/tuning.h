#ifndef TUNING_H
#define TUNING_H

#include "car.h"
#include "parts.h"

#define MAX_PRESETS 5

typedef struct {
    float engineWear;
    float turboWear;
    float transmissionWear;
    float suspensionWear;
    float tiresWear;
    float brakesWear;
    float ecuWear;
    float nitroWear;
} WearState;

typedef struct CarTuning {  // ← AGREGAR "CarTuning" después de "struct"
    int enginePartId;
    int turboPartId;
    int transmissionPartId;
    int suspensionPartId;
    int tiresPartId;
    int brakesPartId;
    int ecuPartId;
    int nitroSystemId;
    
    float nitroRemaining;
    bool nitroActive;
    
    WearState wear;
    
    int currentPreset;
} CarTuning;

typedef struct {
    char name[32];
    int enginePartId;
    int turboPartId;
    int transmissionPartId;
    int suspensionPartId;
    int tiresPartId;
    int brakesPartId;
    int ecuPartId;
    int nitroSystemId;
} TuningPreset;

void InitTuningSystem(void);
void CloseTuningSystem(void);

void InitCarTuning(CarTuning* tuning);
void ApplyTuningToCar(Car* car, const CarTuning* tuning);
void UpdateTuningWear(CarTuning* tuning, const Car* car, float dt);

void SetPartInstalled(CarTuning* tuning, PartCategory category, int partId);
int GetInstalledPartId(const CarTuning* tuning, PartCategory category);

void SaveCarTuning(const CarTuning* tuning, const char* carName);
bool LoadCarTuning(CarTuning* tuning, const char* carName);

void SavePreset(const CarTuning* tuning, int presetIndex, const char* presetName);
void LoadPreset(CarTuning* tuning, int presetIndex);
int GetPresetCount(const char* carName);

float GetTotalPartsWeight(const CarTuning* tuning);
float GetTotalPartsCost(const CarTuning* tuning);

void RepairPart(CarTuning* tuning, PartCategory category, bool fullRepair);
float GetPartWear(const CarTuning* tuning, PartCategory category);

void UseNitro(CarTuning* tuning, float dt);
void ResetNitro(CarTuning* tuning);

#endif
