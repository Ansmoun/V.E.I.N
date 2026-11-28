#include "camera.h"
#include "raymath.h"
#include <math.h>
#include <stddef.h>

void UpdateGameplayCamera(Camera3D *camera, const Car *playerCar, float dt) {
    if (camera == NULL || playerCar == NULL) return;

    float rad = playerCar->rotation * DEG2RAD;
    float distance = 5.0f;   // Era 7.5
	float height = 2.0f;     // Era 2.8

    // 1. POSICIÓN OBJETIVO (Donde la cámara "quiere" estar)
    Vector3 targetCamPos = {
        playerCar->position.x - sinf(rad) * distance,
        playerCar->position.y + height,
        playerCar->position.z - cosf(rad) * distance
    };

    // 2. SPRING CAMERA (Inercia de persecución)
    // A mayor velocidad, más "pereza" tiene la cámara para alcanzar al coche (Sensación de vértigo)
    float speedFactor = fabsf(playerCar->speed) / playerCar->maxSpeed;
    float lagFactor = Lerp(8.0f, 3.5f, speedFactor); 
    
    camera->position.x = Lerp(camera->position.x, targetCamPos.x, lagFactor * dt);
    camera->position.y = Lerp(camera->position.y, targetCamPos.y, lagFactor * dt);
    camera->position.z = Lerp(camera->position.z, targetCamPos.z, lagFactor * dt);

    // 3. TARGET (Mirar ligeramente por delante del morro)
    float lookAhead = 4.0f + speedFactor * 3.0f;
    camera->target.x = playerCar->position.x + sinf(rad) * lookAhead;
    camera->target.y = playerCar->position.y + 0.5f;
    camera->target.z = playerCar->position.z + cosf(rad) * lookAhead;

    // 4. CAMERA SHAKE (Solo a alta velocidad)
if (speedFactor > 0.6f) {
    float shakeAmount = (speedFactor - 0.6f) * 0.04f;
    float time = (float)GetTime();
    camera->position.x += sinf(time * 25.0f) * shakeAmount;
    camera->position.y += cosf(time * 35.0f) * shakeAmount;
}
    // 5. ROLL DE CÁMARA EN CURVAS
    float slipAbs = fabsf(playerCar->visualSlipAngle);
    float rollAmount = 0.0f;
    if (slipAbs > 10.0f) {
        float sign = (playerCar->visualSlipAngle > 0) ? 1.0f : -1.0f;
        rollAmount = sign * ((slipAbs - 10.0f) / 30.0f) * 8.0f;
        rollAmount = Clamp(rollAmount, -8.0f, 8.0f);
    }

    Vector3 viewDir = { camera->target.x - camera->position.x, 0.0f, camera->target.z - camera->position.z };
    float viewLen = sqrtf(viewDir.x * viewDir.x + viewDir.z * viewDir.z);
    Vector3 camRight = {0};
    if (viewLen > 0.001f) {
        camRight.x = -viewDir.z / viewLen;
        camRight.z = viewDir.x / viewLen;
    }

    camera->up.x = camRight.x * (rollAmount * 0.01f);
    camera->up.y = 1.0f;
    camera->up.z = camRight.z * (rollAmount * 0.01f);
    
    float upLen = sqrtf(camera->up.x*camera->up.x + camera->up.y*camera->up.y + camera->up.z*camera->up.z);
    camera->up.x /= upLen; camera->up.y /= upLen; camera->up.z /= upLen;

    // 6. FOV DINÁMICO (Efecto Túnel a alta velocidad)
    camera->fovy = Lerp(60.0f, 75.0f, speedFactor);
}
