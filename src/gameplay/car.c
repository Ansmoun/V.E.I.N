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
    
    // ── INPUT ─────────────────────────────────────────────
    float rawTurn = 0;
    if (IsActionDown(INPUT_LEFT))  rawTurn = 1.0f;
    if (IsActionDown(INPUT_RIGHT)) rawTurn = -1.0f;
    bool accel = IsActionDown(INPUT_ACCELERATE);
    bool brake = IsActionDown(INPUT_BRAKE);
    bool handbrake = IsActionDown(INPUT_HANDBRAKE);
    
    float absSpeed = fabsf(car->speed);
    float speedFactor = Clamp(absSpeed / fmaxf(car->maxSpeed, 1.0f), 0, 1);
    
    // Steering suave
    car->filteredSteering = Lerp(car->filteredSteering, rawTurn, car->steeringSpeed * dt);
    float turnInput = car->filteredSteering;
    
    // ── MOTOR ─────────────────────────────────────────────
    float engineForce = 0;
    if (accel) {
        float gearMult = car->gearMultipliers[car->currentGear];
        float torqueCurve = 1.0f;
        float rpmPct = Clamp(car->rpm / car->maxRpm, 0, 1);
        if (rpmPct < 0.3f) torqueCurve = 0.7f + rpmPct;
        else if (rpmPct > 0.85f) torqueCurve = 1.0f - (rpmPct-0.85f)*2.0f;
        engineForce = car->acceleration * torqueCurve * gearMult;
        if (car->tuning && car->tuning->nitroActive && car->tuning->nitroSystemId > 0) {
            const Part* n = GetPartById(car->tuning->nitroSystemId);
            if (n && n->nitroBoost > 1.0f) engineForce *= n->nitroBoost;
        }
    }
    if (brake) engineForce = -car->braking * 1.3f;
    
    // ── VECTORES ──────────────────────────────────────────
    float rad = car->rotation * DEG2RAD;
    float fwdX = sinf(rad), fwdZ = cosf(rad);
    float rightX = cosf(rad), rightZ = -sinf(rad);
    float vFwd = car->velocityX*fwdX + car->velocityZ*fwdZ;
    float vLat = car->velocityX*rightX + car->velocityZ*rightZ;
    
    vFwd += engineForce * dt;
    
    // ── TRANSFERENCIA DE PESO LONGITUDINAL ────────────────
    // Al acelerar: peso va al eje trasero (más grip atrás, menos delante)
    // Al frenar: peso va al eje delantero (más grip delante, menos atrás)
    float weightTransfer = engineForce / fmaxf(car->weight, 1.0f) * 0.3f;
    weightTransfer = Clamp(weightTransfer, -0.4f, 0.4f);
    float frontGripMult = Clamp(1.0f - weightTransfer, 0.3f, 1.7f);
    float rearGripMult  = Clamp(1.0f + weightTransfer, 0.3f, 1.7f);
    
    // ── DIFERENCIACIÓN FWD/RWD/AWD ────────────────────────
    // FWD: Al acelerar, el eje delantero usa grip para tracción → subviraje
    // RWD: Al acelerar, el eje trasero usa grip para tracción → sobreviraje
    // AWD: Penalización repartida → más estable
    float tractionPenalty = (accel && absSpeed > 2.0f) ? speedFactor * 0.20f : 0;
    if (car->driveType == DRIVE_FWD) {
        frontGripMult -= tractionPenalty;
    } else if (car->driveType == DRIVE_RWD) {
        rearGripMult -= tractionPenalty;
    } else {
        frontGripMult -= tractionPenalty * 0.5f;
        rearGripMult  -= tractionPenalty * 0.5f;
    }
    frontGripMult = Clamp(frontGripMult, 0.3f, 1.7f);
    rearGripMult  = Clamp(rearGripMult, 0.3f, 1.7f);
    
    // ── AGARRE ────────────────────────────────────────────
    float grip = car->friction;
    float speedGripReduction = 1.0f - speedFactor * 0.3f;
    grip *= speedGripReduction;
    
    // Freno de mano: grip casi 0
    if (handbrake) {
        grip *= 0.1f;
        car->angularVelocity += turnInput * 8.0f * dt;
    }
    
    // Tracción: AWD tiene más grip, RWD menos
    if (car->driveType == DRIVE_AWD) grip *= 1.5f;
    else if (car->driveType == DRIVE_FWD) grip *= 1.2f;
    
    // Derrape controlado: si el coche derrapa, no pierde TODO el control
    float slipAngle = atan2f(vLat, fabsf(vFwd)+0.1f);
    if (fabsf(slipAngle) > 0.3f && !handbrake) {
        grip *= (1.0f - car->driftFactor);
    }
    
    // ── DRIFT ORGÁNICO: LIFT-OFF ──────────────────────────
    // Soltar acelerador en curva a alta velocidad reduce grip trasero
    if (!accel && !brake && !handbrake && absSpeed > 8.0f && fabsf(turnInput) > 0.3f) {
        rearGripMult *= 0.75f;
    }
    
    // ── FUERZA LATERAL CON GRIP POR EJE ───────────────────
    float avgGripMult = (frontGripMult + rearGripMult) * 0.5f;
    float lateralForce = -sinf(slipAngle) * grip * avgGripMult;
    vLat += lateralForce * dt;
    
    // Fricción lateral (reduce vLat)
    vLat *= (1.0f - 3.0f * dt);
    
    // Freno motor
    if (!accel && !brake) {
        vFwd *= (1.0f - 0.5f * dt);
    }
    
    // ── ROTACIÓN ──────────────────────────────────────────
    float turnPower = turnInput * car->turnSpeed;
    // A alta velocidad, gira menos
    turnPower *= (1.0f - speedFactor * 0.7f);
    // A baja velocidad, gira normal
    if (absSpeed < 8.0f) turnPower *= (0.5f + absSpeed/16.0f);
    
    float targetAngVel = turnPower * 3.0f;
    // Si está derrapando (vLat alta), la inercia lateral también rota el coche
    targetAngVel += vLat * 0.4f;
    
    // ── EFECTO DE TRACCIÓN EN ROTACIÓN ────────────────────
    // FWD: al acelerar, el morro tiende a abrirse (subviraje)
    // RWD: al acelerar, el morro tiende a cerrarse (sobreviraje)
    if (accel && absSpeed > 3.0f) {
        if (car->driveType == DRIVE_FWD) {
            targetAngVel *= 0.90f;  // Subviraje: gira menos
        } else if (car->driveType == DRIVE_RWD) {
            targetAngVel *= 1.05f;  // Sobreviraje: gira más
        }
        // AWD: neutral
    }
    
    car->angularVelocity = Lerp(car->angularVelocity, targetAngVel, 10.0f * dt);
    car->rotation += car->angularVelocity * dt;
    
    // ── VELOCIDAD FINAL ───────────────────────────────────
    car->velocityX = fwdX*vFwd + rightX*vLat;
    car->velocityZ = fwdZ*vFwd + rightZ*vLat;
    car->speed = sqrtf(car->velocityX*car->velocityX + car->velocityZ*car->velocityZ);
    if (vFwd < 0) car->speed = -car->speed;
    
    car->visualSlipAngle = Lerp(car->visualSlipAngle, slipAngle*RAD2DEG, 15.0f*dt);
    car->driftMomentum = (fabsf(slipAngle) > 0.3f && absSpeed > 8.0f) ?
        fminf(car->driftMomentum+dt*2.0f, 1) : fmaxf(car->driftMomentum-dt*3.0f, 0);
    
    car->position.x += car->velocityX * dt;
    car->position.z += car->velocityZ * dt;
    
    // ── VISUAL ────────────────────────────────────────────
    float targetPitch = 0;
    if (accel) targetPitch = -car->pitchAccel * speedFactor;
    if (brake && car->speed > 0.5f) targetPitch = car->pitchBrake * speedFactor;
    car->pitch = Lerp(car->pitch, targetPitch, car->pitchSpeed*dt);
    
    float lateralG = vLat / car->gForceMultiplier;
    float targetRoll = Clamp((-lateralG - turnInput*speedFactor*0.5f) * car->bodyRollIntensity, -car->maxRoll, car->maxRoll);
    car->roll = Lerp(car->roll, targetRoll, car->rollSpeed*dt);
    
    // ── RPM Y CAMBIOS ─────────────────────────────────────
    if (car->currentGear >= 0 && car->currentGear < 5) {
        float gs = car->gearMaxSpeeds[car->currentGear];
        if (gs > 0.1f) {
            car->rpm = Clamp((absSpeed/gs)*car->maxRpm, car->rpmIdle, car->maxRpm);
            if (accel && absSpeed < 1.0f) car->rpm = fmaxf(car->rpm, car->rpmIdleAccel);
        }
    }
    car->shiftTimer -= dt;
    if (car->shiftTimer <= 0) {
        float rpmPct = car->rpm/car->maxRpm;
        if (car->currentGear < 4 && rpmPct > 0.88f) { car->currentGear++; car->shiftTimer = car->shiftUpDelay; }
        else if (car->currentGear > 0 && rpmPct < 0.30f && absSpeed > 1.0f) { car->currentGear--; car->shiftTimer = car->shiftDownDelay; }
    }
    
    // Límite velocidad máxima
    if (absSpeed > car->maxSpeed) {
        float scale = car->maxSpeed/absSpeed;
        car->velocityX *= scale; car->velocityZ *= scale;
        car->speed = (car->speed>0)?car->maxSpeed:-car->maxSpeed;
    }
    if (car->speed < -8.0f) car->speed = -8.0f;
}
