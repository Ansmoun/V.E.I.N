#include "hud.h"
#include "raylib.h"
#include "input.h"
#include "tuning.h"
#include "ui_core.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>
#include <string.h>

void DrawCarHUD(const Car *car) {
    if (car == NULL) return;

    int speedKmh = (int)(fabsf(car->speed) * 3.6f);
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    // ── Velocímetro (esquina inferior derecha) ──
    int hudX = sw - 200;
    int hudY = sh - 150;

    // Fondo espejo
    DrawRectangle(hudX - 5, hudY - 5, 190, 110, Fade(BLACK, 0.55f));
    DrawRectangleLines(hudX - 5, hudY - 5, 190, 110, Fade(RED, 0.4f));

    // Velocidad
    DrawText(TextFormat("%03d", speedKmh), hudX + 10, hudY, 48, RAYWHITE);
    DrawText("km/h", hudX + 120, hudY + 30, 12, Fade(LIGHTGRAY, 0.7f));

    // Marcha
    char gearStr[2] = "N";
    if (car->speed < -0.1f) gearStr[0] = 'R';
    else if (car->currentGear == 0 && fabsf(car->speed) < 0.1f) gearStr[0] = 'N';
    else gearStr[0] = '1' + car->currentGear;

    DrawText(gearStr, hudX + 10, hudY + 52, 32, GOLD);

    // ── Tacómetro (barra inferior) ──
    int tacoW = 180, tacoH = 6;
    int tacoX = hudX, tacoY = hudY + 92;

    DrawRectangle(tacoX, tacoY, tacoW, tacoH, Fade(WHITE, 0.1f));
    float rpmRatio = Clamp(car->rpm / car->maxRpm, 0.0f, 1.0f);
    int fillW = (int)(tacoW * rpmRatio);

    Color rpmColor = GREEN;
    if (rpmRatio > 0.85f) rpmColor = RED;
    else if (rpmRatio > 0.65f) rpmColor = GOLD;

    DrawRectangle(tacoX, tacoY, fillW, tacoH, rpmColor);
    DrawRectangleLines(tacoX, tacoY, tacoW, tacoH, Fade(WHITE, 0.3f));

    // ── Alerta de freno de mano ──
    if (IsGameplayHandbrakePressed()) {
        if (((int)(GetTime() * 5) % 2) == 0) {
            DrawRectangle(hudX - 5, hudY - 30, 190, 22, Fade(RED, 0.8f));
            DrawText("FRENO DE MANO", hudX + 15, hudY - 27, 12, RAYWHITE);
        }
    }

    // ── Barra de nitro ──
    if (car->tuning != NULL && car->tuning->nitroSystemId > 0) {
        int nitroW = 180, nitroH = 8;
        int nitroX = hudX, nitroY = hudY - 18;

        DrawRectangle(nitroX, nitroY, nitroW, nitroH, Fade(BLACK, 0.7f));

        float nitroPct = car->tuning->nitroRemaining / 100.0f;
        int nitroFill = (int)(nitroW * nitroPct);

        Color nitroColor = LIME;
        if (nitroPct < 0.25f) nitroColor = RED;
        else if (nitroPct < 0.50f) nitroColor = GOLD;

        if (car->tuning->nitroActive) {
            float pulse = UIGetPulse();
            nitroColor.r = (unsigned char)(nitroColor.r * (0.6f + pulse * 0.4f));
            nitroColor.g = (unsigned char)(nitroColor.g * (0.6f + pulse * 0.4f));
            nitroColor.b = (unsigned char)(nitroColor.b * (0.6f + pulse * 0.4f));
        }

        DrawRectangle(nitroX, nitroY, nitroFill, nitroH, nitroColor);
        DrawRectangleLines(nitroX, nitroY, nitroW, nitroH, Fade(WHITE, 0.3f));

        DrawText(car->tuning->nitroActive ? "N2O BOOST!" : "N2O",
                 nitroX + 2, nitroY - 12, 10, car->tuning->nitroActive ? RED : Fade(LIGHTGRAY, 0.7f));
    }

    // ── Indicador de derrape ──
    if (car->driftMomentum > 0.3f) {
        int driftAlpha = (int)(car->driftMomentum * 200);
        DrawText("DRIFT", sw/2 - 30, sh - 60, 18, Fade(GOLD, driftAlpha / 255.0f));
    }
}

void DrawPhysicsDebugHUD(const Car *car) {
    if (car == NULL) return;

    int x = 10, y = 10, font = 12, lh = 16;
    DrawRectangle(x - 4, y - 4, 290, 200, Fade(BLACK, 0.7f));

    const char* dStr = "???";
    if (car->driveType == DRIVE_FWD) dStr = "FWD";
    else if (car->driveType == DRIVE_RWD) dStr = "RWD";
    else if (car->driveType == DRIVE_AWD) dStr = "AWD";

    DrawText(TextFormat("Vel: %.0f km/h | %s | %.0f kg", fabsf(car->speed) * 3.6f, dStr, car->weight), x, y, font, WHITE); y += lh;
    DrawText(TextFormat("RPM: %.0f/%.0f | Marcha: %d", car->rpm, car->maxRpm, car->currentGear + 1), x, y, font, WHITE); y += lh;

    Color slipC = WHITE;
    if (fabsf(car->visualSlipAngle) > 5) slipC = YELLOW;
    if (fabsf(car->visualSlipAngle) > 15) slipC = ORANGE;
    if (fabsf(car->visualSlipAngle) > 30) slipC = RED;
    DrawText(TextFormat("Slip: %+.1f° | AngVel: %+.2f", car->visualSlipAngle, car->angularVelocity), x, y, font, slipC); y += lh;
    DrawText(TextFormat("Drift: %.2f | Pitch: %+.2f | Roll: %+.2f", car->driftMomentum, car->pitch, car->roll), x, y, font, WHITE); y += lh;
    DrawText(TextFormat("Shift: %.2fs | RevCut: %s", car->shiftTimer, car->revLimiterTimer > 0 ? "SI" : "NO"), x, y, font, WHITE); y += lh;

    if (car->tuning && car->tuning->nitroSystemId > 0)
        DrawText(TextFormat("N2O: %.0f%% %s", car->tuning->nitroRemaining, car->tuning->nitroActive ? "ACTIVO" : ""), x, y, font, car->tuning->nitroActive ? RED : LIME);
}
