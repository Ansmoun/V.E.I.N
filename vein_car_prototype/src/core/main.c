#include "raylib.h"
#include "common.h"
#include "car.h"
#include "garage.h"
#include "input.h"
#include "options.h"
#include "menu.h"
#include "gameplay.h"
#include "parts.h"
#include "tuning.h"
#include "ui_core.h"
#include "tuning_menu.h"
#include "config.h"
#include "track.h"

int main(void) {
    // 1. Iniciar ventana con valores por defecto
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(800, 600, "V.E.I.N. Speedcore");
    SetExitKey(KEY_NULL);
    SetTargetFPS(85);

    // 2. Cargar configuración real (Raylib ya está inicializada)
    GameConfig config;
    LoadConfig(&config);
    ApplyConfig(&config);
    UI_SetScale(config.uiScale / 100.0f);

    // 3. Inicializar input y aplicar mapeo
    InitInputSystem();
    SetActionKey(INPUT_ACCELERATE, config.keyAccelerate);
    SetActionKey(INPUT_BRAKE,      config.keyBrake);
    SetActionKey(INPUT_LEFT,       config.keyLeft);
    SetActionKey(INPUT_RIGHT,      config.keyRight);
    SetActionKey(INPUT_HANDBRAKE,  config.keyHandbrake);
    SetActionKey(INPUT_NITRO,      config.keyNitro);

    // 4. Inicializar sistemas
    InitGarage();
    InitPartsSystem();
    InitTuningSystem();
	InitTestTrack();
    // 5. Estado inicial
    GameState currentState = GAME_STATE_MENU;
    bool devMode = false;

    Car playerCar;
    InitCarFromJSON(&playerCar, GetSelectedCarFile());

    Camera3D camera = { 0 };
    camera.position = (Vector3){ 0.0f, 4.0f, -8.0f };
    camera.target = playerCar.position;
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 60.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose()) {
        UpdateSystemInputs(&devMode);
        UpdateDeveloperShortcuts(&devMode, &playerCar);
        float dt = GetFrameTime();

        switch (currentState) {
            case GAME_STATE_LOGO:     UpdateLogoState(&currentState, dt); break;
            case GAME_STATE_MENU:     UpdateMenuState(&currentState, &playerCar); break;
            case GAME_STATE_OPTIONS:  UpdateOptionsMenu(&currentState); break;
            case GAME_STATE_GAMEPLAY: UpdateGameplayState(&playerCar, &camera, &currentState, dt); break;
            case GAME_STATE_GARAGE:   UpdateGarageState(&currentState, &playerCar); break;
            case GAME_STATE_DIALOGUE: UpdateDialogueState(&currentState); break;
            case GAME_STATE_TUNING:   UpdateTuningMenu(&currentState, &playerCar); break;
			case GAME_STATE_EXTRAS:     UpdateExtrasState(&currentState); break;
case GAME_STATE_QUICK_RACE: UpdateQuickRaceState(&currentState); break;
        }

        BeginDrawing();
            ClearBackground(BLACK);
            switch (currentState) {
                case GAME_STATE_LOGO:     DrawLogoState(); break;
                case GAME_STATE_MENU:     DrawMenuState(); break;
                case GAME_STATE_OPTIONS:  DrawOptionsMenu(); break;
                case GAME_STATE_GAMEPLAY: DrawGameplayState(&camera, &playerCar, GetSelectedCarName(), devMode); break;
                case GAME_STATE_GARAGE:   DrawGarageState(); break;
                case GAME_STATE_DIALOGUE: DrawDialogueState(); break;
                case GAME_STATE_TUNING:   DrawTuningMenu(&playerCar); break;
				case GAME_STATE_EXTRAS:     DrawExtrasState(); break;
				case GAME_STATE_QUICK_RACE: DrawQuickRaceState(); break;
            }
            DrawFPS(10, 10);
        EndDrawing();
    }

    CloseTuningSystem();
    ClosePartsSystem();
    CloseGarage();
    CloseWindow();
    return 0;
}
