#ifndef TUNING_MENU_H
#define TUNING_MENU_H

#include "common.h"
#include "car.h"
#include "tuning.h"
#include "parts.h"

void InitTuningMenu(void);
void UpdateTuningMenu(GameState *state, Car *playerCar);
void DrawTuningMenu(const Car *playerCar);

#endif
