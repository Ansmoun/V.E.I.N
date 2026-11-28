#include "track.h"

typedef struct {
    Vector3 position;
    Vector3 size;
    Color color;
} TrackElement;

// ¡CORRECCIÓN 1! Ahora son exactamente 18 elementos, no 40.
#define TRACK_ELEMENT_COUNT 18
static TrackElement testTrack[TRACK_ELEMENT_COUNT];

// ¡CORRECCIÓN 2! Renombrada a DrawDarkAsphaltGrid para que coincida con la llamada
// y con líneas blancas sutiles para contrastar contra el suelo DARKGRAY.
static void DrawDarkAsphaltGrid(void) {
    for (float x = -50; x <= 50; x += 10) {
        DrawLine3D((Vector3){x, 0.02f, -50}, (Vector3){x, 0.02f, 150}, Fade(WHITE, 0.15f));
    }
    for (float z = -50; z <= 150; z += 10) {
        DrawLine3D((Vector3){-50, 0.02f, z}, (Vector3){80, 0.02f, z}, Fade(WHITE, 0.15f));
    }
}

void InitTestTrack(void) {
    int i = 0;
    
    // === RECTA PRINCIPAL (Z: -30 a 30) ===
    testTrack[i++] = (TrackElement){ { -8, 1, 0 }, {1, 2, 60}, GRAY };
    testTrack[i++] = (TrackElement){ {  8, 1, 0 }, {1, 2, 60}, GRAY };
    
    // === HORQUILLA CERRADA - ZONA DE DRIFT (Norte, Z=30) ===
    testTrack[i++] = (TrackElement){ {  0, 1, 30 }, {16, 2, 1}, RED };
    testTrack[i++] = (TrackElement){ { 10, 1, 38 }, {1, 2, 16}, RED };
    testTrack[i++] = (TrackElement){ { 20, 1, 46 }, {20, 2, 1}, RED };
    testTrack[i++] = (TrackElement){ { 30, 1, 38 }, {1, 2, 16}, RED };
    testTrack[i++] = (TrackElement){ { 30, 1, 20 }, {1, 2, 20}, GRAY };
    
    // === RECTA ESTE (Z: 20 a -30) ===
    testTrack[i++] = (TrackElement){ { 22, 1, -5 }, {1, 2, 50}, GRAY };
    
    // === CURVA AMPLIA (Sur, Z=-30) ===
    testTrack[i++] = (TrackElement){ { 22, 1, -30 }, {16, 2, 1}, DARKGREEN };
    testTrack[i++] = (TrackElement){ { 12, 1, -38 }, {1, 2, 16}, DARKGREEN };
    testTrack[i++] = (TrackElement){ {  0, 1, -38 }, {24, 2, 1}, DARKGREEN };
    
    // === CIERRE OESTE ===
    testTrack[i++] = (TrackElement){ { -8, 1, -30 }, {1, 2, 16}, GRAY };
    
    // === CONOS EN ZONA DE DRIFT ===
    testTrack[i++] = (TrackElement){ {  5, 0.5f, 33 }, {0.5f, 1, 0.5f}, YELLOW };
    testTrack[i++] = (TrackElement){ { 15, 0.5f, 40 }, {0.5f, 1, 0.5f}, YELLOW };
    testTrack[i++] = (TrackElement){ { 25, 0.5f, 40 }, {0.5f, 1, 0.5f}, YELLOW };
    
    // === POSTES KILOMÉTRICOS ===
    testTrack[i++] = (TrackElement){ { -10, 3, -15 }, {0.5f, 6, 0.5f}, ORANGE };
    testTrack[i++] = (TrackElement){ { -10, 3,   0 }, {0.5f, 6, 0.5f}, ORANGE };
    testTrack[i++] = (TrackElement){ { -10, 3,  15 }, {0.5f, 6, 0.5f}, ORANGE };
}

void DrawTestTrack(void) {
    // 1. SUELO SÓLIDO DE ASFALTO (Un cubo inmenso que elimina el vacío negro)
    // Lo bajamos a Y = -0.5 para que la superficie quede justo en Y = 0
    DrawCube((Vector3){ 20.0f, -0.5f, 50.0f }, 200.0f, 1.0f, 300.0f, (Color){35, 35, 35, 255});

    // 2. Rejilla técnica para flujo óptico (Sobre el asfalto)
    DrawDarkAsphaltGrid();

    // 3. Muros y elementos (Colores más saturados para contrastar contra el suelo)
    for (int i = 0; i < TRACK_ELEMENT_COUNT; i++) {
        Color c = testTrack[i].color;
        
        // Aclaramos los colores base para que resalten en la pantalla
        if (c.r == 128 && c.g == 128 && c.b == 128) c = LIGHTGRAY; // GRAY -> LIGHTGRAY
        if (c.r == 128 && c.g == 0 && c.b == 0) c = RED;           // MAROON -> RED
        if (c.r == 0 && c.g == 100 && c.b == 0) c = GREEN;         // DARKGREEN -> GREEN

        DrawCube(testTrack[i].position, testTrack[i].size.x, testTrack[i].size.y, testTrack[i].size.z, c);
        DrawCubeWires(testTrack[i].position, testTrack[i].size.x, testTrack[i].size.y, testTrack[i].size.z, BLACK);
    }
}
