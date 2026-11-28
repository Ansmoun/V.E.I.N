#ifndef CAR_H
#define CAR_H

#include "raylib.h"

// Forward declaration para evitar include circular
struct CarTuning;

typedef enum {
    DRIVE_FWD,
    DRIVE_RWD,
    DRIVE_AWD
} DriveType;

typedef struct Car {
    Vector3 position;
    float rotation;

    float speed;
    float velocityX;
    float velocityZ;
    float velocityY;
    bool isGrounded;

    float pitch;
    float roll;
    float targetPitch;
    float targetRoll;

    float weight;
    float maxSpeed;
    float acceleration;
    float braking;
    float friction;
    float turnSpeed;
    float tireScrub;
    float weightTransferAcceleration;
    float weightTransferBraking;
    float bodyRollIntensity;
    float suspensionStiffness;

    float maxRpm;
    float gearMaxSpeeds[5];
    float shiftDelay;
    int currentGear;
    float rpm;
    float shiftTimer;
    float revLimiterTimer;

    float visualSlipAngle;
    float angularVelocity;
    float driftMomentum;
    float lastTurnInput;

    float steeringResponse;
    float yawMultiplier;
    float driftSensitivity;
    float yawInertia;
    float lateralGripMultiplier;
    float handbrakeGripReduction;
    float handbrakeTorque;
    float slipThreshold;
    float dragLongitudinal;
    float frictionLateral;
    float gForceMultiplier;
    float maxRoll;
    // Parámetros de motor (desde JSON)
	float torqueLow;
	float torqueMid;
	float torqueHigh;
	float gearMultipliers[5];
	float startResistance;
	float startResistanceSpeed;
	float revLimiterForce;
	float revLimiterMargin;
	float revLimiterPeriod;
	float revLimiterCut;

	// Parámetros de giro (desde JSON)
	float turnAngleMultiplier;
	float turnAngleHighFactor;

	// Parámetros de física (desde JSON)
	float groundEffectMultiplier;
	float baseGripMultiplier;
	float engineBrakeInertia;

	// Parámetros de cambios (desde JSON)
	float shiftUpDelay;
	float shiftDownDelay;

	// Parámetros de ralentí (desde JSON)
	float rpmIdle;
	float rpmIdleAccel;

	// Parámetros visuales (desde JSON)
	float pitchAccel;
	float pitchBrake;
	float pitchSpeed;
	float rollSpeed;

	// Parámetros de derrape (desde JSON)
	float driftRise;
	float driftFall;

    DriveType driveType;
    char carId[64];

    // Puntero al estado de tuning (NULL si no aplica)
    struct CarTuning* tuning;
} Car;

void InitCarFromJSON(Car *car, const char *filename);
void UpdateCarDriving(Car *car, float dt);

#endif
