#include "car.h"
#include "cJSON.h"
#include "raylib.h"
#include "raymath.h"
#include "input.h"
#include "tuning.h"
#include "parts.h"
#include <math.h>
#include <string.h>

// ============================================================
// UTILIDAD: Cargar datos de un JSON al struct Car
// ============================================================
static void ParseCarJSON(Car *car, cJSON *json) {
    cJSON *item;
    
    if ((item = cJSON_GetObjectItem(json, "driveType"))) {
        if (cJSON_IsString(item)) {
            if (strcmp(item->valuestring, "FWD") == 0) car->driveType = DRIVE_FWD;
            else if (strcmp(item->valuestring, "RWD") == 0) car->driveType = DRIVE_RWD;
            else if (strcmp(item->valuestring, "AWD") == 0) car->driveType = DRIVE_AWD;
        }
    }
    if ((item = cJSON_GetObjectItem(json, "id"))) { if (cJSON_IsString(item)) TextCopy(car->carId, item->valuestring); }
    if ((item = cJSON_GetObjectItem(json, "weight"))) car->weight = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "maxSpeed"))) car->maxSpeed = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "acceleration"))) car->acceleration = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "braking"))) car->braking = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "friction"))) car->friction = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "turnSpeed"))) car->turnSpeed = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "tireScrub"))) car->tireScrub = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "weightTransferAcceleration"))) car->weightTransferAcceleration = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "weightTransferBraking"))) car->weightTransferBraking = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "bodyRollIntensity"))) car->bodyRollIntensity = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "suspensionStiffness"))) car->suspensionStiffness = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "maxRpm"))) car->maxRpm = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "gearMaxSpeeds"))) {
        if (cJSON_IsArray(item)) {
            int size = cJSON_GetArraySize(item);
            for (int i = 0; i < size && i < 5; i++) {
                cJSON *g = cJSON_GetArrayItem(item, i);
                if (g && cJSON_IsNumber(g)) car->gearMaxSpeeds[i] = (float)g->valuedouble;
            }
        }
    }
    if ((item = cJSON_GetObjectItem(json, "gearMultipliers"))) {
        if (cJSON_IsArray(item)) {
            int size = cJSON_GetArraySize(item);
            for (int i = 0; i < size && i < 5; i++) {
                cJSON *g = cJSON_GetArrayItem(item, i);
                if (g && cJSON_IsNumber(g)) car->gearMultipliers[i] = (float)g->valuedouble;
            }
        }
    }
    if ((item = cJSON_GetObjectItem(json, "steeringResponse"))) car->steeringResponse = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "yawMultiplier"))) car->yawMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "driftSensitivity"))) car->driftSensitivity = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "yawInertia"))) car->yawInertia = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "lateralGripMultiplier"))) car->lateralGripMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "handbrakeGripReduction"))) car->handbrakeGripReduction = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "handbrakeTorque"))) car->handbrakeTorque = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "slipThreshold"))) car->slipThreshold = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "dragLongitudinal"))) car->dragLongitudinal = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "frictionLateral"))) car->frictionLateral = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "gForceMultiplier"))) car->gForceMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "maxRoll"))) car->maxRoll = (float)item->valuedouble;

    // Nuevos parámetros
    if ((item = cJSON_GetObjectItem(json, "torqueLow"))) car->torqueLow = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "torqueMid"))) car->torqueMid = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "torqueHigh"))) car->torqueHigh = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "startResistance"))) car->startResistance = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "startResistanceSpeed"))) car->startResistanceSpeed = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "revLimiterForce"))) car->revLimiterForce = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "revLimiterMargin"))) car->revLimiterMargin = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "revLimiterPeriod"))) car->revLimiterPeriod = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "revLimiterCut"))) car->revLimiterCut = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "turnAngleMultiplier"))) car->turnAngleMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "turnAngleHighFactor"))) car->turnAngleHighFactor = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "groundEffectMultiplier"))) car->groundEffectMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "baseGripMultiplier"))) car->baseGripMultiplier = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "engineBrakeInertia"))) car->engineBrakeInertia = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "shiftUpDelay"))) car->shiftUpDelay = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "shiftDownDelay"))) car->shiftDownDelay = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "rpmIdle"))) car->rpmIdle = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "rpmIdleAccel"))) car->rpmIdleAccel = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "pitchAccel"))) car->pitchAccel = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "pitchBrake"))) car->pitchBrake = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "pitchSpeed"))) car->pitchSpeed = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "rollSpeed"))) car->rollSpeed = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "driftRise"))) car->driftRise = (float)item->valuedouble;
    if ((item = cJSON_GetObjectItem(json, "driftFall"))) car->driftFall = (float)item->valuedouble;
}

// ============================================================
// INICIALIZACIÓN DESDE JSON (con base + específico)
// ============================================================
void InitCarFromJSON(Car *car, const char *filename) {
    memset(car, 0, sizeof(Car));
    car->position = (Vector3){ 0.0f, 1.0f, 0.0f };
    car->isGrounded = true;
    car->driveType = DRIVE_RWD;
    car->tuning = NULL;

    // 1. Cargar valores base
    char *baseText = LoadFileText("assets/data/cars/base_car.json");
    if (baseText != NULL) {
        cJSON *baseJson = cJSON_Parse(baseText);
        if (baseJson != NULL) { ParseCarJSON(car, baseJson); cJSON_Delete(baseJson); }
        UnloadFileText(baseText);
    }

    // 2. Sobrescribir con datos del coche específico
    char *jsonText = LoadFileText(filename);
    if (!jsonText) { TraceLog(LOG_WARNING, "InitCarFromJSON: No se pudo cargar %s", filename); return; }
    cJSON *json = cJSON_Parse(jsonText);
    if (!json) { TraceLog(LOG_WARNING, "InitCarFromJSON: JSON invalido en %s", filename); UnloadFileText(jsonText); return; }
    ParseCarJSON(car, json);
    cJSON_Delete(json);
    UnloadFileText(jsonText);
}

// ============================================================
// FÍSICAS DE CONDUCCIÓN (5 fases)
// ============================================================
void UpdateCarDriving(Car *car, float dt) {
    if (!car || !car->isGrounded) return;

    // ============================================================
    // FASE 1: INPUTS
    // ============================================================
    float rawTurn = 0.0f;
    if (IsActionDown(INPUT_LEFT))  rawTurn = 1.0f;
    if (IsActionDown(INPUT_RIGHT)) rawTurn = -1.0f;
    bool accel     = IsActionDown(INPUT_ACCELERATE);
    bool brake     = IsActionDown(INPUT_BRAKE);
    bool handbrake = IsActionDown(INPUT_HANDBRAKE);

    float absSpeed    = fabsf(car->speed);
    float speedFactor = Clamp(absSpeed / fmaxf(car->maxSpeed, 1.0f), 0.0f, 1.0f);

    // Dirección suavizada
    float steerSpeed = Lerp(car->steeringResponse, car->steeringResponse * 0.33f, speedFactor);
    car->lastTurnInput = Lerp(car->lastTurnInput, rawTurn, steerSpeed * dt);
    float turnInput = car->lastTurnInput;

    // Transferencia de peso
    float weightTransfer = 0.0f;
    if (brake) weightTransfer = -car->weightTransferBraking * 0.08f;
    if (accel) weightTransfer = car->weightTransferAcceleration * 0.05f;

    // ============================================================
    // FASE 2: MOTOR
    // ============================================================
    bool revCut = false;
    if (car->rpm >= car->maxRpm - car->revLimiterMargin || car->revLimiterTimer > 0.0f) {
        car->revLimiterTimer += dt;
        if (car->revLimiterTimer > car->revLimiterPeriod) car->revLimiterTimer = 0.0f;
        if (car->revLimiterTimer > car->revLimiterCut) revCut = true;
    }

    float engineForce = 0.0f;
    if (accel) {
        if (revCut) {
            engineForce = -car->acceleration * car->revLimiterForce;
        } else {
            float rpmPercent  = (car->rpm > 0.1f) ? (car->rpm / car->maxRpm) : 0.0f;
            float torqueCurve = car->torqueMid;
            if (rpmPercent < 0.25f)
                torqueCurve = car->torqueLow + (rpmPercent / 0.25f) * (car->torqueMid - car->torqueLow);
            else if (rpmPercent > 0.75f)
                torqueCurve = car->torqueMid - ((rpmPercent - 0.75f) / 0.25f) * (car->torqueMid - car->torqueHigh);

            float gearMult = car->gearMultipliers[car->currentGear];

            float startRes = 1.0f;
            if (absSpeed < car->startResistanceSpeed)
                startRes = car->startResistance + (absSpeed / car->startResistanceSpeed) * (1.0f - car->startResistance);

            float tractionBoost = (weightTransfer > 0.0f) ? 1.15f : 0.95f;
            engineForce = car->acceleration * torqueCurve * gearMult * startRes * tractionBoost;

            // Nitro
            if (car->tuning && car->tuning->nitroActive && car->tuning->nitroSystemId > 0) {
                const Part* n = GetPartById(car->tuning->nitroSystemId);
                if (n && n->nitroBoost > 1.0f) engineForce *= n->nitroBoost;
            }
        }
    }

    if (brake) {
        float brakeEff = (weightTransfer < 0.0f) ? 1.25f : 1.0f;
        if (car->speed > 0.5f) engineForce = -car->braking * brakeEff;
        else if (car->speed > -8.0f) engineForce = -car->acceleration * 0.6f;
    }

    // ============================================================
    // FASE 3: FÍSICAS
    // ============================================================
    float rad = car->rotation * DEG2RAD;
    float fwdX = sinf(rad), fwdZ = cosf(rad);
    float rightX = cosf(rad), rightZ = -sinf(rad);

    float vFwd = car->velocityX * fwdX + car->velocityZ * fwdZ;
    float vLat = car->velocityX * rightX + car->velocityZ * rightZ;

    vFwd += engineForce * dt;

    float slipAngle   = atan2f(vLat, fabsf(vFwd) + 0.1f);
    float groundEffect = 1.0f + speedFactor * car->groundEffectMultiplier;
    float lateralGrip  = car->friction * car->lateralGripMultiplier * groundEffect;

    // Opción A: SIN DERRAPE NATURAL - Solo derrapa con freno de mano
    if (handbrake) {
        lateralGrip *= car->handbrakeGripReduction;
        car->angularVelocity += turnInput * car->handbrakeTorque * dt;
    } else {
        lateralGrip *= car->baseGripMultiplier;
    }

    float lateralForce = -sinf(slipAngle) * lateralGrip;
    vLat += lateralForce * dt;

    // Drag y fricción
    vFwd *= (1.0f - car->dragLongitudinal * dt);
    vLat *= (1.0f - car->frictionLateral * 0.15f * dt);

    // Freno motor + inercia residual
    if (!accel && !brake) {
        vFwd *= (1.0f - car->friction * 0.02f * dt);
        if (absSpeed > 5.0f) {
            float residual = car->acceleration * car->engineBrakeInertia * dt;
            vFwd += (car->speed > 0) ? residual : -residual;
        }
    }

    // ============================================================
    // FASE 4: ROTACIÓN (con límite por coche)
    // ============================================================
    float maxTurnLow  = car->turnSpeed * car->turnAngleMultiplier;
    float maxTurnHigh = maxTurnLow * car->turnAngleHighFactor;
    float maxTurnAngle = Lerp(maxTurnLow, maxTurnHigh, speedFactor) * DEG2RAD;

    float turnPower = turnInput * car->turnSpeed * (1.5f - speedFactor * 1.2f);
    if (absSpeed < 5.0f) turnPower *= absSpeed / 5.0f;

    float targetAngVel = turnPower * car->yawMultiplier;
    float maxAngVel = maxTurnAngle / dt;
    if (fabsf(targetAngVel) > maxAngVel)
        targetAngVel = (targetAngVel > 0 ? 1.0f : -1.0f) * maxAngVel;

    car->angularVelocity = Lerp(car->angularVelocity, targetAngVel, car->yawInertia * dt);
    car->rotation += car->angularVelocity * dt;

    // Recomponer velocidades
    car->velocityX = fwdX * vFwd + rightX * vLat;
    car->velocityZ = fwdZ * vFwd + rightZ * vLat;
    car->speed = sqrtf(car->velocityX * car->velocityX + car->velocityZ * car->velocityZ);
    if (vFwd < 0.0f) car->speed = -car->speed;

    // Slip visual + derrape
    car->visualSlipAngle = Lerp(car->visualSlipAngle, slipAngle * RAD2DEG, 12.0f * dt);
    if (fabsf(car->visualSlipAngle) > 15.0f && absSpeed > 10.0f)
        car->driftMomentum = fminf(car->driftMomentum + dt * car->driftRise, 1.0f);
    else
        car->driftMomentum = fmaxf(car->driftMomentum - dt * car->driftFall, 0.0f);

    car->position.x += car->velocityX * dt;
    car->position.z += car->velocityZ * dt;

    // ============================================================
    // FASE 5: VISUAL (Pitch, Roll, RPM, Cambios)
    // ============================================================
    float targetPitch = 0.0f;
    if (accel) targetPitch = -car->pitchAccel * speedFactor;
    if (brake && car->speed > 0.5f) targetPitch = car->pitchBrake * speedFactor;

    float turnGForce = turnInput * speedFactor * car->bodyRollIntensity * 0.5f;
    float lateralG = (vLat / car->gForceMultiplier);
    float targetRoll = (-lateralG - turnGForce) * car->bodyRollIntensity;
    targetRoll = Clamp(targetRoll, -car->maxRoll, car->maxRoll);

    car->pitch += (targetPitch - car->pitch) * car->pitchSpeed * dt;
    car->roll  += (targetRoll - car->roll) * car->rollSpeed * dt;

    // RPM
    if (car->currentGear >= 0 && car->currentGear < 5) {
        float maxGearSpeed = car->gearMaxSpeeds[car->currentGear];
        if (maxGearSpeed > 0.1f) {
            car->rpm = (absSpeed / maxGearSpeed) * car->maxRpm;
            if (absSpeed < 0.5f && !accel) car->rpm = car->rpmIdle;
            else if (absSpeed < 1.0f && accel) car->rpm = fmaxf(car->rpm, car->rpmIdleAccel);
            if (revCut) car->rpm = car->maxRpm - 550.0f;
            car->rpm = Clamp(car->rpm, 0.0f, car->maxRpm);
        }
    }

    // Cambios de marcha
    car->shiftTimer -= dt;
    if (car->shiftTimer <= 0.0f) {
        float rpmPercent = car->rpm / car->maxRpm;
        float speedKmh = absSpeed * 3.6f;
        if (car->currentGear < 4 && rpmPercent > 0.90f && speedKmh > car->gearMaxSpeeds[car->currentGear] * 0.7f) {
            car->currentGear++;
            car->shiftTimer = car->shiftUpDelay;
        } else if (car->currentGear > 0 && rpmPercent < 0.35f && absSpeed > 1.0f) {
            car->currentGear--;
            car->shiftTimer = car->shiftDownDelay;
        }
    }

    // Límite de velocidad máxima
    if (absSpeed > car->maxSpeed) {
        float scale = car->maxSpeed / absSpeed;
        car->velocityX *= scale;
        car->velocityZ *= scale;
        car->speed = (car->speed > 0) ? car->maxSpeed : -car->maxSpeed;
    }
    if (car->speed < -8.0f) car->speed = -8.0f;
}
