#ifndef MENU_H
#define MENU_H

#include "common.h"
#include "car.h"

typedef enum {
    MAIN_MENU_CAREER,
    MAIN_MENU_QUICK_RACE,
    MAIN_MENU_GARAGE,
    MAIN_MENU_EXTRAS,
    MAIN_MENU_OPTIONS,
    MAIN_MENU_COUNT
} MainMenuLine;

// Logo
void UpdateLogoState(GameState *state, float dt);
void DrawLogoState(void);

// Menú principal
void UpdateMenuState(GameState *state, Car *playerCar);
void DrawMenuState(void);

// Diálogos
void UpdateDialogueState(GameState *state);
void DrawDialogueState(void);

// Extras
void UpdateExtrasState(GameState *state);
void DrawExtrasState(void);

// Carrera rápida
void UpdateQuickRaceState(GameState *state);
void DrawQuickRaceState(void);

#endif
