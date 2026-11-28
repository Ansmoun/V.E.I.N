#ifndef CONFIG_H
#define CONFIG_H

#include <stdbool.h>

// Estructura de configuración
typedef struct {
    // Video
    int screenWidth;
    int screenHeight;
    bool fullscreen;
    bool vsync;
    int fpsCap;
    int uiScale; 
    
    // Controles
    int keyAccelerate;
    int keyBrake;
    int keyLeft;
    int keyRight;
    int keyHandbrake;
    int keyNitro;
} GameConfig;

// Carga configuración desde vein_config.ini. Si no existe, crea uno con defaults.
void LoadConfig(GameConfig *cfg);

// Guarda configuración actual a vein_config.ini
void SaveConfig(const GameConfig *cfg);

// Aplica la configuración cargada al sistema (ventana, input, etc.)
void ApplyConfig(const GameConfig *cfg);

#endif
