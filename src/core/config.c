#include "config.h"
#include "raylib.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define CONFIG_FILE "vein_config.ini"

static void SetDefaults(GameConfig *cfg) {
    cfg->screenWidth = 800;
    cfg->screenHeight = 600;
    cfg->fullscreen = false;
    cfg->vsync = true;
    cfg->fpsCap = 85;
    cfg->uiScale = 100;
    cfg->keyAccelerate = KEY_W;
    cfg->keyBrake = KEY_S;
    cfg->keyLeft = KEY_A;
    cfg->keyRight = KEY_D;
    cfg->keyHandbrake = KEY_SPACE;
    cfg->keyNitro = KEY_LEFT_SHIFT;
}

static char* FindIniValue(const char *iniText, const char *section, const char *key) {
    if (iniText == NULL) return NULL;
    char searchSection[128];
    snprintf(searchSection, sizeof(searchSection), "[%s]", section);
    const char *ptr = strstr(iniText, searchSection);
    if (ptr == NULL) return NULL;
    char searchKey[128];
    snprintf(searchKey, sizeof(searchKey), "%s=", key);
    ptr = strstr(ptr, searchKey);
    if (ptr == NULL) return NULL;
    ptr += strlen(searchKey);
    static char value[256];
    int i = 0;
    while (*ptr && *ptr != '\n' && *ptr != '\r' && i < 255) value[i++] = *ptr++;
    value[i] = '\0';
    while (i > 0 && (value[i-1] == ' ' || value[i-1] == '\t')) value[--i] = '\0';
    return value;
}

static int FindIniValueInt(const char *iniText, const char *section, const char *key, int defaultVal) {
    char *val = FindIniValue(iniText, section, key);
    if (val == NULL) return defaultVal;
    return atoi(val);
}

static int StringToKey(const char *str) {
    if (str == NULL) return KEY_SPACE;
    if (strcmp(str, "SPACE") == 0) return KEY_SPACE;
    if (strcmp(str, "ENTER") == 0) return KEY_ENTER;
    if (strcmp(str, "LSHIFT") == 0) return KEY_LEFT_SHIFT;
    if (strcmp(str, "RSHIFT") == 0) return KEY_RIGHT_SHIFT;
    if (strcmp(str, "LCTRL") == 0) return KEY_LEFT_CONTROL;
    if (strcmp(str, "RCTRL") == 0) return KEY_RIGHT_CONTROL;
    if (strcmp(str, "LALT") == 0) return KEY_LEFT_ALT;
    if (strcmp(str, "RALT") == 0) return KEY_RIGHT_ALT;
    if (strcmp(str, "TAB") == 0) return KEY_TAB;
    if (strlen(str) == 1) return (int)(unsigned char)str[0];
    return KEY_SPACE;
}

static const char* KeyToString(int key) {
    switch (key) {
        case KEY_SPACE: return "SPACE";
        case KEY_ENTER: return "ENTER";
        case KEY_LEFT_SHIFT: return "LSHIFT";
        case KEY_RIGHT_SHIFT: return "RSHIFT";
        case KEY_LEFT_CONTROL: return "LCTRL";
        case KEY_RIGHT_CONTROL: return "RCTRL";
        case KEY_LEFT_ALT: return "LALT";
        case KEY_RIGHT_ALT: return "RALT";
        case KEY_TAB: return "TAB";
    }
    if (key >= 32 && key <= 126) {
        static char letter[2] = {0};
        letter[0] = (char)key;
        return letter;
    }
    return "SPACE";
}

void LoadConfig(GameConfig *cfg) {
    SetDefaults(cfg);
    if (!FileExists(CONFIG_FILE)) { SaveConfig(cfg); return; }
    char *iniText = LoadFileText(CONFIG_FILE);
    if (iniText == NULL) { SaveConfig(cfg); return; }
    cfg->screenWidth = FindIniValueInt(iniText, "Video", "resolution_width", cfg->screenWidth);
    cfg->screenHeight = FindIniValueInt(iniText, "Video", "resolution_height", cfg->screenHeight);
    cfg->fullscreen = FindIniValueInt(iniText, "Video", "fullscreen", 0) == 1;
    cfg->vsync = FindIniValueInt(iniText, "Video", "vsync", 1) == 1;
    cfg->fpsCap = FindIniValueInt(iniText, "Video", "fpscap", cfg->fpsCap);
    cfg->uiScale = FindIniValueInt(iniText, "Video", "uiscale", 100);
    char *val;
    val = FindIniValue(iniText, "Controls", "accelerate"); if (val) cfg->keyAccelerate = StringToKey(val);
    val = FindIniValue(iniText, "Controls", "brake"); if (val) cfg->keyBrake = StringToKey(val);
    val = FindIniValue(iniText, "Controls", "left"); if (val) cfg->keyLeft = StringToKey(val);
    val = FindIniValue(iniText, "Controls", "right"); if (val) cfg->keyRight = StringToKey(val);
    val = FindIniValue(iniText, "Controls", "handbrake"); if (val) cfg->keyHandbrake = StringToKey(val);
    val = FindIniValue(iniText, "Controls", "nitro"); if (val) cfg->keyNitro = StringToKey(val);
    UnloadFileText(iniText);
}

void SaveConfig(const GameConfig *cfg) {
    char buffer[1024];
    snprintf(buffer, sizeof(buffer),
        "[Video]\nresolution_width=%d\nresolution_height=%d\nfullscreen=%d\nvsync=%d\nfpscap=%d\nuiscale=%d\n\n[Controls]\naccelerate=%s\nbrake=%s\nleft=%s\nright=%s\nhandbrake=%s\nnitro=%s\n",
        cfg->screenWidth, cfg->screenHeight, cfg->fullscreen ? 1 : 0, cfg->vsync ? 1 : 0, cfg->fpsCap, cfg->uiScale,
        KeyToString(cfg->keyAccelerate), KeyToString(cfg->keyBrake), KeyToString(cfg->keyLeft),
        KeyToString(cfg->keyRight), KeyToString(cfg->keyHandbrake), KeyToString(cfg->keyNitro));
    SaveFileText(CONFIG_FILE, buffer);
}

void ApplyConfig(const GameConfig *cfg) {
    SetWindowSize(cfg->screenWidth, cfg->screenHeight);
    bool currentlyFullscreen = IsWindowState(FLAG_FULLSCREEN_MODE);
    if (cfg->fullscreen != currentlyFullscreen) ToggleFullscreen();
    if (cfg->vsync) SetWindowState(FLAG_VSYNC_HINT);
    else ClearWindowState(FLAG_VSYNC_HINT);
    SetTargetFPS(cfg->fpsCap);
}
