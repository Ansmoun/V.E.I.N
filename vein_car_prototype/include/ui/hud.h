#ifndef HUD_H
#define HUD_H

#include "car.h"

// Renderiza toda la interfaz de conducción (velocímetro, marchas, tacómetro y alertas)
void DrawCarHUD(const Car *car);
// HUD de diagnóstico para desarrollo (activar con F1)
void DrawPhysicsDebugHUD(const Car *car);

#endif // HUD_H
