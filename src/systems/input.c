#include "input.h"
#include "car.h"
#include "common.h"
#include <stddef.h>

static int actionMapping[INPUT_ACTION_COUNT];

void InitInputSystem(void) {
    actionMapping[INPUT_ACCELERATE] = KEY_W;
    actionMapping[INPUT_BRAKE]      = KEY_S;
    actionMapping[INPUT_LEFT]       = KEY_A;
    actionMapping[INPUT_RIGHT]      = KEY_D;
    actionMapping[INPUT_HANDBRAKE]  = KEY_SPACE;
    actionMapping[INPUT_NITRO]      = KEY_LEFT_SHIFT;
}

int GetActionKey(GameAction action) {
    if (action < 0 || action >= INPUT_ACTION_COUNT) return 0;
    return actionMapping[action];
}

void SetActionKey(GameAction action, int key) {
    if (action >= 0 && action < INPUT_ACTION_COUNT) {
        actionMapping[action] = key;
    }
}

bool IsActionDown(GameAction action) {
    return IsKeyDown(actionMapping[action]);
}

bool IsActionPressed(GameAction action) {
    return IsKeyPressed(actionMapping[action]);
}

bool IsMenuUpPressed(void)      { return (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)); }
bool IsMenuDownPressed(void)    { return (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)); }
bool IsMenuLeftPressed(void)    { return (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)); }
bool IsMenuRightPressed(void)   { return (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)); }
bool IsMenuConfirmPressed(void) { return (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)); }

void UpdateSystemInputs(bool *devMode) {
    if (IsKeyPressed(KEY_F3)) {
        *devMode = !(*devMode);
    }
}

void UpdateDeveloperShortcuts(bool *devMode, struct Car *playerCar) {
    if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyDown(KEY_LEFT_SHIFT)) {
        if (IsKeyPressed(KEY_P)) *devMode = !(*devMode);
        if (IsKeyPressed(KEY_ONE)) SetTargetFPS(TARGET_FPS);
        if (IsKeyPressed(KEY_R)) {
            if (playerCar != NULL) {
                playerCar->position = (Vector3){ 0.0f, 0.0f, 0.0f };
                playerCar->speed = 0.0f;
                playerCar->rotation = 0.0f;
                playerCar->pitch = 0.0f;
                playerCar->roll = 0.0f;
            }
        }
    }
}

bool IsMenuGaragePressed(void)        { return IsKeyPressed(KEY_G); }
bool IsGameplayExitPressed(void)      { return IsKeyPressed(KEY_ESCAPE); }
bool IsTriggerDialoguePressed(void)   { return false; }
bool IsDialogueAdvancePressed(void)   { return IsKeyPressed(KEY_SPACE); }
bool IsGameplayHandbrakePressed(void) { return IsActionDown(INPUT_HANDBRAKE); }
bool IsGameplayNitroDown(void)        { return IsActionDown(INPUT_NITRO); }

const char* GetKeyNameStr(int key) {
    if (key >= KEY_A && key <= KEY_Z) {
        static char letter[2] = {0};
        letter[0] = (char)key;
        return letter;
    }
    switch (key) {
        case KEY_SPACE:        return "ESPACIO";
        case KEY_ENTER:        return "ENTER";
        case KEY_UP:           return "ARRIBA";
        case KEY_DOWN:         return "ABAJO";
        case KEY_LEFT:         return "IZQUIERDA";
        case KEY_RIGHT:        return "DERECHA";
        case KEY_LEFT_SHIFT:   return "L-SHIFT";
        case KEY_RIGHT_SHIFT:  return "R-SHIFT";
        case KEY_LEFT_CONTROL: return "L-CTRL";
        case KEY_RIGHT_CONTROL:return "R-CTRL";
        case KEY_LEFT_ALT:     return "L-ALT";
        case KEY_RIGHT_ALT:    return "R-ALT";
        case KEY_TAB:          return "TAB";
        case KEY_ZERO:         return "0";
        case KEY_ONE:          return "1";
        case KEY_TWO:          return "2";
        case KEY_THREE:        return "3";
        case KEY_FOUR:         return "4";
        case KEY_FIVE:         return "5";
        case KEY_SIX:          return "6";
        case KEY_SEVEN:        return "7";
        case KEY_EIGHT:        return "8";
        case KEY_NINE:         return "9";
        case KEY_F1:           return "F1";
        case KEY_F2:           return "F2";
        case KEY_F3:           return "F3";
        case KEY_F4:           return "F4";
        case KEY_F5:           return "F5";
        default:               return "OTRA TECLA";
    }
}
