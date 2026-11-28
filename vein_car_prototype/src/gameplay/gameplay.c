#include "gameplay.h"
#include "raylib.h"
#include "rlgl.h"
#include "physics.h"
#include "input.h"
#include "hud.h"
#include "track.h"
#include "tuning.h"
#include "ui_core.h"   // <-- AÑADE ESTA LÍNEA
#include <math.h>
#include <string.h>

void UpdateGameplayState(Car *playerCar, Camera3D *camera, GameState *state, float dt) {
    // === NITRO: Actualizar estado antes de las físicas ===
    if (playerCar->tuning != NULL) {
        if (IsGameplayNitroDown()) {
            UseNitro(playerCar->tuning, dt);
        } else {
            playerCar->tuning->nitroActive = false;
        }
    }

    UpdateCarDriving(playerCar, dt);
    UpdateUniversalPhysics(playerCar, dt);
    UpdateGameplayCamera(camera, playerCar, dt);

    // === DESGASTE: Actualizar después de las físicas ===
    if (playerCar->tuning != NULL) {
        UpdateTuningWear(playerCar->tuning, playerCar, dt);
    }

    if (IsGameplayExitPressed()) *state = GAME_STATE_MENU;
}

static void DrawDebugCar(const Car *playerCar) {
    rlPushMatrix();
        rlTranslatef(playerCar->position.x, playerCar->position.y, playerCar->position.z);
        rlRotatef(playerCar->rotation, 0.0f, 1.0f, 0.0f);
        rlRotatef(playerCar->roll, 0.0f, 0.0f, 1.0f);
        rlRotatef(playerCar->pitch, 1.0f, 0.0f, 0.0f);

        DrawCube((Vector3){0, 0.35f, 0}, 1.6f, 0.4f, 3.2f, RED);
        DrawCubeWires((Vector3){0, 0.35f, 0}, 1.6f, 0.4f, 3.2f, MAROON);
        DrawCube((Vector3){0, 0.7f, -0.5f}, 1.3f, 0.3f, 1.4f, DARKBLUE);
        DrawCubeWires((Vector3){0, 0.7f, -0.5f}, 1.3f, 0.3f, 1.4f, BLUE);
        DrawCube((Vector3){0, 0.2f, -1.7f}, 0.4f, 0.15f, 0.3f, ORANGE);
        DrawCube((Vector3){0, 0.65f, 1.4f}, 1.8f, 0.1f, 0.3f, DARKGRAY);

        float wheelRadius = 0.25f, wheelWidth = 0.2f, wheelY = 0.22f, wheelX = 0.9f;
        float wf = -1.0f, wr = 1.0f;
        DrawCylinder((Vector3){-wheelX, wheelY, wf}, wheelRadius, wheelRadius, wheelWidth, 8, DARKGRAY);
        DrawCylinder((Vector3){ wheelX, wheelY, wf}, wheelRadius, wheelRadius, wheelWidth, 8, DARKGRAY);
        DrawCylinder((Vector3){-wheelX, wheelY, wr}, wheelRadius, wheelRadius, wheelWidth, 8, DARKGRAY);
        DrawCylinder((Vector3){ wheelX, wheelY, wr}, wheelRadius, wheelRadius, wheelWidth, 8, DARKGRAY);

        DrawSphere((Vector3){-0.5f, 0.3f, -1.55f}, 0.1f, YELLOW);
        DrawSphere((Vector3){ 0.5f, 0.3f, -1.55f}, 0.1f, YELLOW);
        DrawSphere((Vector3){-0.5f, 0.3f, 1.55f}, 0.1f, RED);
        DrawSphere((Vector3){ 0.5f, 0.3f, 1.55f}, 0.1f, RED);
    rlPopMatrix();

    float absSlip = fabsf(playerCar->visualSlipAngle);
    if (absSlip > 3.0f) {
        float gripModifier = 0.4f;
        if (playerCar->driveType == DRIVE_AWD) gripModifier = 0.70f;
        if (playerCar->driveType == DRIVE_FWD) gripModifier = 0.20f;

        float moveAngle = (playerCar->rotation * DEG2RAD) +
                          (playerCar->visualSlipAngle * DEG2RAD * (1.0f - gripModifier));

        Vector3 moveDir = { sinf(moveAngle), 0.35f, cosf(moveAngle) };
        float slipLen = 2.0f + absSlip * 0.1f;
        Vector3 startPos = { playerCar->position.x, playerCar->position.y + 0.35f, playerCar->position.z };
        Vector3 endPos = { startPos.x + moveDir.x * slipLen, startPos.y, startPos.z + moveDir.z * slipLen };

        Color slipColor = YELLOW;
        if (absSlip > 15.0f) slipColor = ORANGE;
        if (absSlip > 30.0f) slipColor = RED;

        DrawLine3D(startPos, endPos, slipColor);
        DrawSphere(endPos, 0.15f, slipColor);
    }

    float noseAngle = playerCar->rotation * DEG2RAD;
    Vector3 noseDir = { sinf(noseAngle), 0.35f, cosf(noseAngle) };
    Vector3 noseStart = { playerCar->position.x, playerCar->position.y + 0.35f, playerCar->position.z };
    Vector3 noseEnd = { noseStart.x + noseDir.x * 2.5f, noseStart.y, noseStart.z + noseDir.z * 2.5f };
    DrawLine3D(noseStart, noseEnd, WHITE);
}

void DrawGameplayState(const Camera3D *camera, const Car *playerCar, const char *carName, bool devMode) {
    BeginMode3D(*camera);
        DrawTestTrack();
        DrawDebugCar(playerCar);
    EndMode3D();

    DrawText(TextFormat("Auto: %s", carName), 20, 50, 18, WHITE);
    DrawText(TextFormat("Vel: %.1f km/h", playerCar->speed * 3.6f), 20, 80, 18, GREEN);
    DrawText("[ESC] Volver al Menu", 20, 110, 14, GRAY);

    DrawCarHUD(playerCar);

    if (devMode) {
        int panelWidth = 300, panelHeight = 380;
        int posX = GetScreenWidth() - panelWidth - 10, posY = 10;
        int font = 12, lineH = 22, y = posY + 15;

        DrawRectangle(posX, posY, panelWidth, panelHeight, Fade(BLACK, 0.80f));
        DrawRectangleLines(posX, posY, panelWidth, panelHeight, LIME);
        DrawText("=== TELEMETRIA DEV (F3) ===", posX + 10, y, font, LIME);
        y += lineH + 4;

        DrawText(TextFormat("Pos: %.1f, %.1f, %.1f", playerCar->position.x, playerCar->position.y, playerCar->position.z), posX + 10, y, font, RAYWHITE);
        y += lineH;
        DrawText(TextFormat("Angulo: %.1f | Roll: %.1f | Pitch: %.1f", playerCar->rotation, playerCar->roll, playerCar->pitch), posX + 10, y, font, RAYWHITE);
        y += lineH + 4;

        DrawLine(posX + 10, y, posX + panelWidth - 10, y, DARKGRAY);
        y += 6;

        const char *driveStr = (playerCar->driveType == DRIVE_FWD) ? "FWD" : (playerCar->driveType == DRIVE_RWD) ? "RWD" : "AWD";
        Color driveColor = (playerCar->driveType == DRIVE_RWD) ? ORANGE : (playerCar->driveType == DRIVE_FWD) ? SKYBLUE : GREEN;
        DrawText(TextFormat("Drive: %s | Peso: %.0f kg", driveStr, playerCar->weight), posX + 10, y, font, driveColor);
        y += lineH;
        DrawText(TextFormat("Speed: %.1f u/s (%.0f km/h)", playerCar->speed, fabsf(playerCar->speed) * 3.6f), posX + 10, y, font, RAYWHITE);
        y += lineH;

        float absSlip = fabsf(playerCar->visualSlipAngle);
        Color slipColor = RAYWHITE;
        if (absSlip > 5.0f) slipColor = YELLOW;
        if (absSlip > 15.0f) slipColor = ORANGE;
        if (absSlip > 30.0f) slipColor = RED;
        DrawText(TextFormat("Slip: %+.1f deg", playerCar->visualSlipAngle), posX + 10, y, font, slipColor);
        y += lineH;
        DrawText(TextFormat("AngVel: %+.2f | DriftMom: %.2f", playerCar->angularVelocity, playerCar->driftMomentum), posX + 10, y, font, RAYWHITE);
        y += lineH;
        DrawText(TextFormat("RPM: %.0f / %.0f (Gear %d)", playerCar->rpm, playerCar->maxRpm, playerCar->currentGear + 1), posX + 10, y, font, LIME);
        y += lineH;
        DrawText(TextFormat("ShiftTimer: %.2fs | RevCut: %s", playerCar->shiftTimer, (playerCar->revLimiterTimer > 0.0f) ? "SI" : "NO"), posX + 10, y, font, (playerCar->revLimiterTimer > 0.0f) ? RED : RAYWHITE);
        y += lineH + 4;

        // Info de Nitro en dev mode
        if (playerCar->tuning != NULL && playerCar->tuning->nitroSystemId > 0) {
            DrawLine(posX + 10, y, posX + panelWidth - 10, y, DARKGRAY);
            y += 6;
            Color nitroColor = playerCar->tuning->nitroActive ? RED : LIME;
            DrawText(TextFormat("NITRO: %.0f%% [%s]", playerCar->tuning->nitroRemaining, playerCar->tuning->nitroActive ? "ACTIVO" : "OK"), posX + 10, y, font, nitroColor);
            y += lineH;
        }

        DrawLine(posX + 10, y, posX + panelWidth - 10, y, DARKGRAY);
        y += 6;

        char inputStr[128] = "Inputs: ";
        if (IsActionDown(INPUT_ACCELERATE)) strcat(inputStr, "ACC ");
        if (IsActionDown(INPUT_BRAKE)) strcat(inputStr, "BRK ");
        if (IsActionDown(INPUT_HANDBRAKE)) strcat(inputStr, "H-BRAKE ");
        if (IsActionDown(INPUT_NITRO)) strcat(inputStr, "N2O ");
        if (IsActionDown(INPUT_LEFT)) strcat(inputStr, "L ");
        if (IsActionDown(INPUT_RIGHT)) strcat(inputStr, "R ");
        DrawText(inputStr, posX + 10, y, font, SKYBLUE);
        y += lineH;

        DrawText(TextFormat("FPS: %d", GetFPS()), posX + 10, y, font, LIME);
    }
}
