#include "options.h"
#include "input.h"
#include "raylib.h"
#include "ui_core.h"
#include "config.h"
#include <stddef.h>
#include <string.h>
#include <stdio.h>

typedef enum { OPT_SCREEN_MAIN, OPT_SCREEN_GRAPHICS, OPT_SCREEN_CONTROLS } OptionsScreen;
static OptionsScreen currentScreen = OPT_SCREEN_MAIN;
typedef enum { MAIN_GRAPHICS, MAIN_CONTROLS, MAIN_BACK, MAIN_COUNT } MainOption;
typedef enum { GFX_RESOLUTION, GFX_FULLSCREEN, GFX_VSYNC, GFX_FPSCAP, GFX_UISCALE, GFX_BACK, GFX_COUNT } GraphicsOption;
typedef enum { CTRL_ACCEL, CTRL_BRAKE, CTRL_LEFT, CTRL_RIGHT, CTRL_HANDBRAKE, CTRL_NITRO, CTRL_BACK, CTRL_COUNT } ControlsOption;

static int mainLine = MAIN_GRAPHICS, gfxLine = GFX_RESOLUTION, ctrlLine = CTRL_ACCEL;
static bool isWaitingForKey = false;
static GameConfig currentConfig;
static bool configLoaded = false;

static void EnsureConfigLoaded(void) { if (!configLoaded) { LoadConfig(&currentConfig); configLoaded = true; } }
static void SaveCurrentConfig(void) { SaveConfig(&currentConfig); }

void UpdateOptionsMenu(GameState *state) {
    EnsureConfigLoaded();
    if (isWaitingForKey) {
        int pressedKey = GetKeyPressed();
        if (IsKeyPressed(KEY_ESCAPE)) { isWaitingForKey = false; return; }
        if (pressedKey != 0 && pressedKey != KEY_ENTER) {
            GameAction a = (GameAction)(ctrlLine - CTRL_ACCEL);
            switch (a) {
                case INPUT_ACCELERATE: currentConfig.keyAccelerate = pressedKey; break;
                case INPUT_BRAKE: currentConfig.keyBrake = pressedKey; break;
                case INPUT_LEFT: currentConfig.keyLeft = pressedKey; break;
                case INPUT_RIGHT: currentConfig.keyRight = pressedKey; break;
                case INPUT_HANDBRAKE: currentConfig.keyHandbrake = pressedKey; break;
                case INPUT_NITRO: currentConfig.keyNitro = pressedKey; break;
                default: break;
            }
            SetActionKey(a, pressedKey); SaveCurrentConfig(); isWaitingForKey = false;
        }
        return;
    }
    if (IsKeyPressed(KEY_ESCAPE)) {
        if (currentScreen == OPT_SCREEN_MAIN) *state = GAME_STATE_MENU;
        else currentScreen = OPT_SCREEN_MAIN;
        return;
    }
    switch (currentScreen) {
        case OPT_SCREEN_MAIN:
            if (IsMenuDownPressed()) mainLine = (mainLine+1)%MAIN_COUNT;
            if (IsMenuUpPressed()) mainLine = (mainLine-1+MAIN_COUNT)%MAIN_COUNT;
            if (IsMenuConfirmPressed()) {
                switch (mainLine) {
                    case MAIN_GRAPHICS: currentScreen = OPT_SCREEN_GRAPHICS; gfxLine = GFX_RESOLUTION; break;
                    case MAIN_CONTROLS: currentScreen = OPT_SCREEN_CONTROLS; ctrlLine = CTRL_ACCEL; break;
                    case MAIN_BACK: *state = GAME_STATE_MENU; break;
                }
            }
            break;
        case OPT_SCREEN_GRAPHICS:
            if (IsMenuDownPressed()) gfxLine = (gfxLine+1)%GFX_COUNT;
            if (IsMenuUpPressed()) gfxLine = (gfxLine-1+GFX_COUNT)%GFX_COUNT;
            switch (gfxLine) {
                case GFX_RESOLUTION: {
                    int nw=640,nh=480;
                    if (IsMenuRightPressed()) {
                        if (currentConfig.screenWidth==640) {nw=800;nh=600;}
                        else if (currentConfig.screenWidth==800) {nw=1024;nh=768;}
                        else if (currentConfig.screenWidth==1024) {nw=1280;nh=720;}
                        else if (currentConfig.screenWidth==1280&&currentConfig.screenHeight==720) {nw=1280;nh=1024;}
                        currentConfig.screenWidth=nw; currentConfig.screenHeight=nh; SetWindowSize(nw,nh); SaveCurrentConfig();
                    }
                    if (IsMenuLeftPressed()) {
                        if (currentConfig.screenWidth==1280&&currentConfig.screenHeight==1024) {nw=1280;nh=720;}
                        else if (currentConfig.screenWidth==1280) {nw=1024;nh=768;}
                        else if (currentConfig.screenWidth==1024) {nw=800;nh=600;}
                        else if (currentConfig.screenWidth==800) {nw=640;nh=480;}
                        else {nw=1280;nh=1024;}
                        currentConfig.screenWidth=nw; currentConfig.screenHeight=nh; SetWindowSize(nw,nh); SaveCurrentConfig();
                    }
                    break;
                }
                case GFX_FULLSCREEN:
                    if (IsMenuLeftPressed()||IsMenuRightPressed()||IsMenuConfirmPressed())
                        { currentConfig.fullscreen=!currentConfig.fullscreen; ToggleFullscreen(); SaveCurrentConfig(); }
                    break;
                case GFX_VSYNC:
                    if (IsMenuLeftPressed()||IsMenuRightPressed()||IsMenuConfirmPressed()) {
                        currentConfig.vsync=!currentConfig.vsync;
                        if (currentConfig.vsync) SetWindowState(FLAG_VSYNC_HINT); else ClearWindowState(FLAG_VSYNC_HINT);
                        SaveCurrentConfig();
                    }
                    break;
                case GFX_FPSCAP: {
                    int caps[]={30,60,85,120,240,500,0};
                    if (IsMenuRightPressed()) {
                        int idx=0; for (int i=0;i<7;i++) if (caps[i]==currentConfig.fpsCap) {idx=(i+1)%7; break;}
                        currentConfig.fpsCap=caps[idx]; SetTargetFPS(currentConfig.fpsCap); SaveCurrentConfig();
                    }
                    if (IsMenuLeftPressed()) {
                        int idx=0; for (int i=0;i<7;i++) if (caps[i]==currentConfig.fpsCap) {idx=(i-1+7)%7; break;}
                        currentConfig.fpsCap=caps[idx]; SetTargetFPS(currentConfig.fpsCap); SaveCurrentConfig();
                    }
                    break;
                }
                case GFX_UISCALE:
                    if (IsMenuRightPressed()) {
                        currentConfig.uiScale += 5;
                        if (currentConfig.uiScale > 150) currentConfig.uiScale = 150;
                        UI_SetScale(currentConfig.uiScale / 100.0f);
                        SaveCurrentConfig();
                    }
                    if (IsMenuLeftPressed()) {
                        currentConfig.uiScale -= 5;
                        if (currentConfig.uiScale < 50) currentConfig.uiScale = 50;
                        UI_SetScale(currentConfig.uiScale / 100.0f);
                        SaveCurrentConfig();
                    }
                    break;
                case GFX_BACK:
                    if (IsMenuConfirmPressed()) currentScreen = OPT_SCREEN_MAIN;
                    break;
            }
            break;
        case OPT_SCREEN_CONTROLS:
            if (IsMenuDownPressed()) ctrlLine = (ctrlLine+1)%CTRL_COUNT;
            if (IsMenuUpPressed()) ctrlLine = (ctrlLine-1+CTRL_COUNT)%CTRL_COUNT;
            if (ctrlLine>=CTRL_ACCEL && ctrlLine<=CTRL_NITRO) { if (IsMenuConfirmPressed()) isWaitingForKey = true; }
            else if (ctrlLine==CTRL_BACK) { if (IsMenuConfirmPressed()) currentScreen = OPT_SCREEN_MAIN; }
            break;
    }
}

static void DrawMainOptions(void) {
    float s = UIGetScale();
    const char* labels[] = {"GRAFICOS","CONTROLES","VOLVER AL MENU"};
    const char* descs[] = {"Resolucion, FPS, pantalla completa, V-Sync","Mapeo de teclas de conduccion","Regresa al menu principal"};
    for (int i = 0; i < MAIN_COUNT; i++) {
        int y = (int)(120*s) + i * (int)(70*s);
        if (i == mainLine) {
            DrawRectangle(30, y-8, GetScreenWidth()-60, (int)(60*s), Fade(RED, 0.25f));
            DrawRectangleLines(30, y-8, GetScreenWidth()-60, (int)(60*s), RED);
            DrawText(">>", 45, y+5, (int)(28*s), GOLD);
        }
        DrawText(labels[i], 90, y, (int)(28*s), (i==mainLine)?RAYWHITE:LIGHTGRAY);
        DrawText(descs[i], 90, y+(int)(28*s), (int)(12*s), Fade(GRAY, 0.8f));
    }
}

static void DrawGraphicsOptions(void) {
    EnsureConfigLoaded();
    float s = UIGetScale();
    char resText[32], fpsText[32], uiScaleText[32];
    snprintf(resText, sizeof(resText), "%dx%d", currentConfig.screenWidth, currentConfig.screenHeight);
    snprintf(fpsText, sizeof(fpsText), currentConfig.fpsCap==0 ? "SIN LIMITE" : "%d FPS", currentConfig.fpsCap);
    snprintf(uiScaleText, sizeof(uiScaleText), "%d%%", currentConfig.uiScale);
    const char* labels[] = {"Resolucion:","Pantalla Completa:","V-Sync:","Limite de FPS:","Tamano de interfaz:","VOLVER"};
    const char* values[] = {resText, currentConfig.fullscreen?"SI":"NO", currentConfig.vsync?"ACTIVO":"DESACTIVO", fpsText, uiScaleText, NULL};
    for (int i = 0; i < GFX_COUNT; i++) {
        int y = (int)(120*s) + i * (int)(45*s);
        bool sel = (i==gfxLine), back = (i==GFX_BACK);
        if (sel) { DrawRectangle(30, y-4, GetScreenWidth()-60, (int)(30*s), Fade(RED,0.20f)); DrawText(">", 45, y, (int)(20*s), GOLD); }
        DrawText(labels[i], 70, y, (int)(18*s), sel?(back?GOLD:RAYWHITE):LIGHTGRAY);
        if (values[i]) {
            int vx = GetScreenWidth()-50-MeasureText(values[i], (int)(18*s));
            DrawText(TextFormat("< %s >", values[i]), vx-10, y, (int)(18*s), sel?GOLD:LIGHTGRAY);
        }
    }
}

static void DrawControlsOptions(void) {
    EnsureConfigLoaded();
    float s = UIGetScale();
    const char* labels[] = {"Acelerar:","Frenar / Reversa:","Girar Izquierda:","Girar Derecha:","Freno de Mano:","Nitro (NOS):","VOLVER"};
    int keys[] = {currentConfig.keyAccelerate, currentConfig.keyBrake, currentConfig.keyLeft, currentConfig.keyRight, currentConfig.keyHandbrake, currentConfig.keyNitro, 0};
    for (int i = 0; i < CTRL_COUNT; i++) {
        int y = (int)(120*s) + i * (int)(48*s);
        bool sel = (i==ctrlLine), back = (i==CTRL_BACK), map = (i>=CTRL_ACCEL && i<=CTRL_NITRO);
        if (sel) { DrawRectangle(30, y-4, GetScreenWidth()-60, (int)(30*s), Fade(RED,0.20f)); DrawText(">", 45, y, (int)(20*s), GOLD); }
        Color tc = sel ? (back?GOLD:RAYWHITE) : LIGHTGRAY;
        if (sel && isWaitingForKey && map) tc = RED;
        DrawText(labels[i], 70, y, (int)(18*s), tc);
        if (map) {
            const char* dk = GetKeyNameStr(keys[i]);
            if (sel && isWaitingForKey) dk = "PULSA UNA TECLA...";
            int vx = GetScreenWidth()-50-MeasureText(dk, (int)(18*s));
            DrawText(TextFormat("[ %s ]", dk), vx-10, y, (int)(18*s), tc);
        }
    }
}

void DrawOptionsMenu(void) {
    UIDrawOptionsBackground();
    switch (currentScreen) {
        case OPT_SCREEN_MAIN: UIDrawTitle("OPCIONES", "Configuracion general del juego", 28, 14); DrawMainOptions(); break;
        case OPT_SCREEN_GRAPHICS: UIDrawTitle("GRAFICOS", "Configuracion de video y rendimiento", 28, 14); DrawGraphicsOptions(); break;
        case OPT_SCREEN_CONTROLS: UIDrawTitle("CONTROLES", "Mapeo de teclas de conduccion", 28, 14); DrawControlsOptions(); break;
    }
    if (isWaitingForKey) UIDrawFooter("[ PULSA UNA TECLA... ]  |  [ESC] Cancelar");
    else UIDrawFooter("[FLECHAS] Navegar    [ENTER] Modificar    [ESC] Volver");
}
