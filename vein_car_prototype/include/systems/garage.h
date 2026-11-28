#ifndef GARAGE_H
#define GARAGE_H

#include "common.h"
#include "car.h"
#include "tuning.h"

// Información de presentación de un coche (desde cars_info.json)
typedef struct {
    char id[64];
    char displayName[64];
    int year;
    int horsepower;
    char description[256];
    char quote[128];
    char championships[256];
    char engine[64];
    char transmission[64];
    char weightDist[64];
} CarInfo;

void InitGarage(void);
void CloseGarage(void);

const char* GetSelectedCarFile(void);
const char* GetSelectedCarName(void);
CarTuning* GetPlayerTuning(void);

// Obtiene la info de presentación de un coche por ID
const CarInfo* GetCarInfo(const char* carId);

void UpdateGarageState(GameState *state, Car *playerCar);
void DrawGarageState(void);

#endif
