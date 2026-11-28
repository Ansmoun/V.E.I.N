#ifndef CAR_SIM_H
#define CAR_SIM_H

#include "car.h"

void CarSimReset(CarState *s, const CarParams *p);
void CarSimUpdate(CarState *s, const CarParams *p, const CarInput *in, float dt);

#endif
