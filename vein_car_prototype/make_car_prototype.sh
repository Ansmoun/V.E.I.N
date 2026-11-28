#!/bin/bash
set -e

DIR="vein_car_prototype"

if [ -d "$DIR" ]; then
    echo "[ERROR] $DIR ya existe. Borralo o cambia el nombre del directorio."
    exit 1
fi

mkdir -p "$DIR"
cd "$DIR"

# ============================================================
# car.h
# ============================================================
cat > car.h << 'EOF'
#ifndef CAR_H
#define CAR_H

#include "raylib.h"
#include <stdbool.h>

#define CAR_MAX_TORQUE_POINTS 8
#define CAR_MAX_GEARS 6

#define CAR_PI 3.141592653589793f
#define CAR_DEG2RAD 0.0174532925199433f
#define CAR_RAD2DEG 57.29577951308232f

typedef enum {
    CAR_FWD = 0,
    CAR_RWD = 1,
    CAR_AWD = 2
} CarDriveType;

typedef struct CarParams {
    int sim_hz;

    float gravity_mps2;

    float mass_kg;
    float wheelbase_m;
    float weight_front;
    float cg_height_m;
    float track_m;
    float inertia_yaw_kg_m2;

    float max_steer_rad;
    float steer_rate;
    float steer_speed_fade;

    float throttle_rate;
    float brake_rate;
    float handbrake_rate;

    float yaw_damping;

    float tire_mu;
    float cornering_front_n_rad;
    float cornering_rear_n_rad;
    float load_sensitivity;
    float handbrake_rear_grip_loss;

    float spring_front_n_m;
    float spring_rear_n_m;
    float damping_front_n_s_m;
    float damping_rear_n_s_m;

    float brake_torque_front_nm;
    float brake_torque_rear_nm;
    float handbrake_brake_scale;

    float engine_idle_rpm;
    float engine_max_rpm;
    float engine_brake_scale;

    int torque_curve_count;
    float torque_curve_rpm[CAR_MAX_TORQUE_POINTS];
    float torque_curve_nm[CAR_MAX_TORQUE_POINTS];

    int gear_count;
    float gear_ratios[CAR_MAX_GEARS];
    float final_drive;
    float wheel_radius_m;
    float torque_split_front;
    float shift_up_delay_s;
    float shift_down_delay_s;

    float drag_n_per_mps2;
    float rolling_resistance;

    float drivetrain_efficiency;
    float low_speed_threshold_mps;

    CarDriveType drive_type;
} CarParams;

typedef struct CarInput {
    float throttle;
    float brake;
    float steer;      // positivo = derecha
    bool handbrake;
} CarInput;

typedef struct CarState {
    Vector3 pos;

    float yaw_rad;

    float vel_x;
    float vel_z;

    float yaw_rate_radps;
    float steer_rad;

    float throttle;
    float brake;
    float handbrake;

    float rpm;
    int gear;
    float shift_timer;

    float pitch_rad;
    float roll_rad;

    float load_front_n;
    float load_rear_n;

    float slip_front_rad;
    float slip_rear_rad;

    float force_front_n;
    float force_rear_n;

    float drive_force_n;
    float brake_force_n;

    float accel_long_mps2;
    float accel_lat_mps2;

    float v_long_mps;
    float v_lat_mps;
} CarState;

#endif
EOF

# ============================================================
# car_data.h
# ============================================================
cat > car_data.h << 'EOF'
#ifndef CAR_DATA_H
#define CAR_DATA_H

#include "car.h"

bool CarDataLoad(const char *path, CarParams *out);

#endif
EOF

# ============================================================
# car_data.c
# ============================================================
cat > car_data.c << 'EOF'
#include "car_data.h"
#include "raylib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static float ClampfData(float v, float min, float max) {
    if (v < min) return min;
    if (v > max) return max;
    return v;
}

static void CarDataSetDefaults(CarParams *p) {
    memset(p, 0, sizeof(CarParams));

    p->sim_hz = 120;
    p->gravity_mps2 = 9.81f;

    p->mass_kg = 950.0f;
    p->wheelbase_m = 2.40f;
    p->weight_front = 0.53f;
    p->cg_height_m = 0.50f;
    p->track_m = 1.45f;
    p->inertia_yaw_kg_m2 = 1300.0f;

    p->max_steer_rad = 32.0f * CAR_DEG2RAD;
    p->steer_rate = 4.5f;
    p->steer_speed_fade = 0.035f;

    p->throttle_rate = 6.0f;
    p->brake_rate = 8.0f;
    p->handbrake_rate = 8.0f;

    p->yaw_damping = 0.15f;

    p->tire_mu = 1.05f;
    p->cornering_front_n_rad = 52000.0f;
    p->cornering_rear_n_rad = 56000.0f;
    p->load_sensitivity = 0.85f;
    p->handbrake_rear_grip_loss = 0.75f;

    p->spring_front_n_m = 22000.0f;
    p->spring_rear_n_m = 20000.0f;
    p->damping_front_n_s_m = 3500.0f;
    p->damping_rear_n_s_m = 3200.0f;

    p->brake_torque_front_nm = 900.0f;
    p->brake_torque_rear_nm = 700.0f;
    p->handbrake_brake_scale = 1.5f;

    p->engine_idle_rpm = 1100.0f;
    p->engine_max_rpm = 7500.0f;
    p->engine_brake_scale = 0.12f;

    p->torque_curve_count = 5;
    p->torque_curve_rpm[0] = 1500.0f;
    p->torque_curve_rpm[1] = 3000.0f;
    p->torque_curve_rpm[2] = 5000.0f;
    p->torque_curve_rpm[3] = 6500.0f;
    p->torque_curve_rpm[4] = 7500.0f;

    p->torque_curve_nm[0] = 70.0f;
    p->torque_curve_nm[1] = 100.0f;
    p->torque_curve_nm[2] = 125.0f;
    p->torque_curve_nm[3] = 140.0f;
    p->torque_curve_nm[4] = 135.0f;

    p->gear_count = 5;
    p->gear_ratios[0] = 3.2f;
    p->gear_ratios[1] = 2.1f;
    p->gear_ratios[2] = 1.5f;
    p->gear_ratios[3] = 1.2f;
    p->gear_ratios[4] = 1.0f;

    p->final_drive = 4.1f;
    p->wheel_radius_m = 0.30f;
    p->torque_split_front = 0.5f;
    p->shift_up_delay_s = 0.25f;
    p->shift_down_delay_s = 0.20f;

    p->drag_n_per_mps2 = 0.45f;
    p->rolling_resistance = 0.015f;

    p->drivetrain_efficiency = 0.90f;
    p->low_speed_threshold_mps = 1.5f;

    p->drive_type = CAR_RWD;
}

static char* FindKey(char *text, const char *section, const char *key) {
    if (!text || !section || !key) return NULL;

    char pattern[80];
    snprintf(pattern, sizeof(pattern), "[%s]", section);

    char *sec = strstr(text, pattern);
    if (!sec) return NULL;

    sec += strlen(pattern);
    char *next = strchr(sec, '[');

    size_t keylen = strlen(key);
    char *p = sec;

    while (p && (!next || p < next)) {
        while (*p == '\n' || *p == '\r' || *p == ' ' || *p == '\t') p++;

        if (*p == '\0') break;
        if (*p == '[') break;

        if (*p == ';' || *p == '#') {
            char *nl = strchr(p, '\n');
            if (!nl) break;
            p = nl + 1;
            continue;
        }

        if (strncmp(p, key, keylen) == 0) {
            char *q = p + keylen;
            while (*q == ' ' || *q == '\t') q++;

            if (*q == '=') {
                q++;
                while (*q == ' ' || *q == '\t') q++;
                return q;
            }
        }

        char *nl = strchr(p, '\n');
        if (!nl) break;
        p = nl + 1;
    }

    return NULL;
}

static float GetFloat(char *text, const char *section, const char *key, float def) {
    char *v = FindKey(text, section, key);
    if (!v) return def;
    return strtof(v, NULL);
}

static int GetInt(char *text, const char *section, const char *key, int def) {
    char *v = FindKey(text, section, key);
    if (!v) return def;
    return (int)strtol(v, NULL, 10);
}

static int GetFloatArray(char *text, const char *section, const char *key, float *out, int maxCount) {
    char *v = FindKey(text, section, key);
    if (!v || !out || maxCount <= 0) return 0;

    int count = 0;

    while (count < maxCount) {
        char *end = NULL;
        float f = strtof(v, &end);

        if (end == v) break;

        out[count++] = f;
        v = end;

        while (*v == ' ' || *v == '\t' || *v == ',') v++;

        if (*v == '\n' || *v == '\r' || *v == '\0') break;
    }

    return count;
}

bool CarDataLoad(const char *path, CarParams *out) {
    if (!out) return false;

    CarDataSetDefaults(out);

    char *text = LoadFileText(path);
    if (!text) return false;

    out->sim_hz = GetInt(text, "meta", "sim_hz", out->sim_hz);

    char *drive = FindKey(text, "meta", "drive_type");
    if (drive) {
        if (strncmp(drive, "FWD", 3) == 0) out->drive_type = CAR_FWD;
        else if (strncmp(drive, "AWD", 3) == 0) out->drive_type = CAR_AWD;
        else out->drive_type = CAR_RWD;
    }

    out->gravity_mps2 = GetFloat(text, "world", "gravity_mps2", out->gravity_mps2);

    out->drivetrain_efficiency = GetFloat(text, "sim", "drivetrain_efficiency", out->drivetrain_efficiency);
    out->engine_brake_scale = GetFloat(text, "sim", "engine_brake_scale", out->engine_brake_scale);
    out->low_speed_threshold_mps = GetFloat(text, "sim", "low_speed_threshold_mps", out->low_speed_threshold_mps);
    out->yaw_damping = GetFloat(text, "sim", "yaw_damping", out->yaw_damping);

    out->throttle_rate = GetFloat(text, "input", "throttle_rate", out->throttle_rate);
    out->brake_rate = GetFloat(text, "input", "brake_rate", out->brake_rate);
    out->handbrake_rate = GetFloat(text, "input", "handbrake_rate", out->handbrake_rate);
    out->steer_speed_fade = GetFloat(text, "input", "steer_speed_fade", out->steer_speed_fade);

    out->mass_kg = GetFloat(text, "vehicle", "mass_kg", out->mass_kg);
    out->wheelbase_m = GetFloat(text, "vehicle", "wheelbase_m", out->wheelbase_m);
    out->weight_front = GetFloat(text, "vehicle", "weight_front", out->weight_front);
    out->cg_height_m = GetFloat(text, "vehicle", "cg_height_m", out->cg_height_m);
    out->track_m = GetFloat(text, "vehicle", "track_m", out->track_m);
    out->inertia_yaw_kg_m2 = GetFloat(text, "vehicle", "inertia_yaw_kg_m2", out->inertia_yaw_kg_m2);

    float max_steer_deg = GetFloat(text, "vehicle", "max_steer_deg", out->max_steer_rad / CAR_DEG2RAD);
    out->max_steer_rad = max_steer_deg * CAR_DEG2RAD;

    out->steer_rate = GetFloat(text, "vehicle", "steer_rate", out->steer_rate);

    out->tire_mu = GetFloat(text, "tires", "mu", out->tire_mu);
    out->cornering_front_n_rad = GetFloat(text, "tires", "cornering_front_n_rad", out->cornering_front_n_rad);
    out->cornering_rear_n_rad = GetFloat(text, "tires", "cornering_rear_n_rad", out->cornering_rear_n_rad);
    out->load_sensitivity = GetFloat(text, "tires", "load_sensitivity", out->load_sensitivity);
    out->handbrake_rear_grip_loss = GetFloat(text, "tires", "handbrake_rear_grip_loss", out->handbrake_rear_grip_loss);

    out->spring_front_n_m = GetFloat(text, "suspension", "spring_front_n_m", out->spring_front_n_m);
    out->spring_rear_n_m = GetFloat(text, "suspension", "spring_rear_n_m", out->spring_rear_n_m);
    out->damping_front_n_s_m = GetFloat(text, "suspension", "damping_front_n_s_m", out->damping_front_n_s_m);
    out->damping_rear_n_s_m = GetFloat(text, "suspension", "damping_rear_n_s_m", out->damping_rear_n_s_m);

    out->brake_torque_front_nm = GetFloat(text, "brakes", "brake_torque_front_nm", out->brake_torque_front_nm);
    out->brake_torque_rear_nm = GetFloat(text, "brakes", "brake_torque_rear_nm", out->brake_torque_rear_nm);
    out->handbrake_brake_scale = GetFloat(text, "brakes", "handbrake_brake_scale", out->handbrake_brake_scale);

    out->engine_idle_rpm = GetFloat(text, "engine", "idle_rpm", out->engine_idle_rpm);
    out->engine_max_rpm = GetFloat(text, "engine", "max_rpm", out->engine_max_rpm);

    float rpm[CAR_MAX_TORQUE_POINTS];
    float nm[CAR_MAX_TORQUE_POINTS];

    int rpmCount = GetFloatArray(text, "engine", "torque_curve_rpm", rpm, CAR_MAX_TORQUE_POINTS);
    int nmCount = GetFloatArray(text, "engine", "torque_curve_nm", nm, CAR_MAX_TORQUE_POINTS);

    if (rpmCount > 0 && nmCount > 0) {
        int count = rpmCount < nmCount ? rpmCount : nmCount;
        if (count > CAR_MAX_TORQUE_POINTS) count = CAR_MAX_TORQUE_POINTS;

        out->torque_curve_count = count;

        for (int i = 0; i < count; i++) {
            out->torque_curve_rpm[i] = rpm[i];
            out->torque_curve_nm[i] = nm[i];
        }
    }

    int gearCountIni = GetInt(text, "transmission", "gear_count", 0);
    float ratios[CAR_MAX_GEARS];
    int gearLoaded = GetFloatArray(text, "transmission", "gear_ratios", ratios, CAR_MAX_GEARS);

    if (gearLoaded > 0) {
        int gc = gearCountIni > 0 ? gearCountIni : gearLoaded;

        if (gc > gearLoaded) gc = gearLoaded;
        if (gc > CAR_MAX_GEARS) gc = CAR_MAX_GEARS;

        out->gear_count = gc;

        for (int i = 0; i < gc; i++) {
            out->gear_ratios[i] = ratios[i];
        }
    }

    out->final_drive = GetFloat(text, "transmission", "final_drive", out->final_drive);
    out->wheel_radius_m = GetFloat(text, "transmission", "wheel_radius_m", out->wheel_radius_m);
    out->torque_split_front = GetFloat(text, "transmission", "torque_split_front", out->torque_split_front);
    out->shift_up_delay_s = GetFloat(text, "transmission", "shift_up_delay_s", out->shift_up_delay_s);
    out->shift_down_delay_s = GetFloat(text, "transmission", "shift_down_delay_s", out->shift_down_delay_s);

    out->drag_n_per_mps2 = GetFloat(text, "aero", "drag_n_per_mps2", out->drag_n_per_mps2);
    out->rolling_resistance = GetFloat(text, "aero", "rolling_resistance", out->rolling_resistance);

    out->weight_front = ClampfData(out->weight_front, 0.10f, 0.90f);

    if (out->inertia_yaw_kg_m2 <= 0.0f) {
        out->inertia_yaw_kg_m2 = out->mass_kg * out->wheelbase_m * out->wheelbase_m * 0.2f;
    }

    if (out->sim_hz < 30) out->sim_hz = 30;
    if (out->sim_hz > 240) out->sim_hz = 240;

    UnloadFileText(text);
    return true;
}
EOF

# ============================================================
# car_sim.h
# ============================================================
cat > car_sim.h << 'EOF'
#ifndef CAR_SIM_H
#define CAR_SIM_H

#include "car.h"

void CarSimReset(CarState *s, const CarParams *p);
void CarSimUpdate(CarState *s, const CarParams *p, const CarInput *in, float dt);

#endif
EOF

# ============================================================
# car_sim.c
# ============================================================
cat > car_sim.c << 'EOF'
#include "car_sim.h"

#include <math.h>
#include <string.h>

static float Clampf(float v, float min, float max) {
    if (v < min) return min;
    if (v > max) return max;
    return v;
}

static float MoveTowards(float current, float target, float rate, float dt) {
    if (current < target) {
        current += rate * dt;
        if (current > target) current = target;
    } else {
        current -= rate * dt;
        if (current < target) current = target;
    }
    return current;
}

static float EngineTorqueNm(const CarParams *p, float rpm) {
    if (p->torque_curve_count <= 0) return 0.0f;

    if (rpm <= p->torque_curve_rpm[0]) return p->torque_curve_nm[0];

    for (int i = 1; i < p->torque_curve_count; i++) {
        if (rpm <= p->torque_curve_rpm[i]) {
            float x0 = p->torque_curve_rpm[i - 1];
            float x1 = p->torque_curve_rpm[i];
            float y0 = p->torque_curve_nm[i - 1];
            float y1 = p->torque_curve_nm[i];

            float dx = x1 - x0;
            if (fabsf(dx) < 0.001f) return y1;

            float t = (rpm - x0) / dx;
            return y0 + t * (y1 - y0);
        }
    }

    return p->torque_curve_nm[p->torque_curve_count - 1];
}

void CarSimReset(CarState *s, const CarParams *p) {
    if (!s || !p) return;

    memset(s, 0, sizeof(CarState));

    s->pos = (Vector3){0, 0, 0};
    s->yaw_rad = 0.0f;
    s->rpm = p->engine_idle_rpm;
    s->gear = 0;
    s->shift_timer = 0.0f;
}

void CarSimUpdate(CarState *s, const CarParams *p, const CarInput *in, float dt) {
    if (!s || !p || !in || dt <= 0.0f) return;

    float mass = fmaxf(p->mass_kg, 1.0f);
    float wheelbase = fmaxf(p->wheelbase_m, 0.5f);
    float track = fmaxf(p->track_m, 0.5f);
    float wheel_radius = fmaxf(p->wheel_radius_m, 0.05f);
    float inertia = fmaxf(p->inertia_yaw_kg_m2, 1.0f);
    float g = fmaxf(p->gravity_mps2, 0.1f);

    s->throttle = MoveTowards(s->throttle, in->throttle, p->throttle_rate, dt);
    s->brake = MoveTowards(s->brake, in->brake, p->brake_rate, dt);
    s->handbrake = MoveTowards(s->handbrake, in->handbrake ? 1.0f : 0.0f, p->handbrake_rate, dt);

    float speedBefore = sqrtf(s->vel_x * s->vel_x + s->vel_z * s->vel_z);

    float steer_limit = 1.0f / (1.0f + speedBefore * p->steer_speed_fade);
    float steer_target = in->steer * p->max_steer_rad * steer_limit;
    s->steer_rad = MoveTowards(s->steer_rad, steer_target, p->steer_rate, dt);

    float sy = sinf(s->yaw_rad);
    float cy = cosf(s->yaw_rad);

    float fwd_x = sy;
    float fwd_z = cy;

    float right_x = cy;
    float right_z = -sy;

    float v_long = s->vel_x * fwd_x + s->vel_z * fwd_z;
    float v_lat = s->vel_x * right_x + s->vel_z * right_z;
    float speed = sqrtf(v_long * v_long + v_lat * v_lat);

    int gear = s->gear;

    if (p->gear_count <= 0) {
        gear = 0;
    } else {
        if (gear < 0) gear = 0;
        if (gear >= p->gear_count) gear = p->gear_count - 1;
    }

    float gear_ratio = (p->gear_count > 0) ? p->gear_ratios[gear] : 1.0f;

    float static_front = mass * g * p->weight_front;
    float static_rear = mass * g * (1.0f - p->weight_front);

    float transfer_long = mass * s->accel_long_mps2 * p->cg_height_m / wheelbase;

    float load_f = static_front - transfer_long;
    float load_r = static_rear + transfer_long;

    load_f = fmaxf(load_f, 1.0f);
    load_r = fmaxf(load_r, 1.0f);

    float nominal_f = fmaxf(static_front, 1.0f);
    float nominal_r = fmaxf(static_rear, 1.0f);

    float load_scale_f = powf(fmaxf(load_f / nominal_f, 0.01f), p->load_sensitivity);
    float load_scale_r = powf(fmaxf(load_r / nominal_r, 0.01f), p->load_sensitivity);

    float rear_hand_scale = 1.0f - s->handbrake * p->handbrake_rear_grip_loss;
    rear_hand_scale = fmaxf(rear_hand_scale, 0.05f);

    float mu_f = p->tire_mu * load_scale_f;
    float mu_r = p->tire_mu * load_scale_r * rear_hand_scale;

    float max_long_f = mu_f * load_f;
    float max_long_r = mu_r * load_r;

    bool want_reverse = (s->brake > 0.05f && s->throttle < 0.05f && fabsf(v_long) < 0.8f);

    float engine_torque = EngineTorqueNm(p, s->rpm);
    float wheel_force = 0.0f;

    if (s->throttle > 0.001f) {
        wheel_force = engine_torque * s->throttle * gear_ratio * p->final_drive * p->drivetrain_efficiency / wheel_radius;
    } else if (want_reverse) {
        wheel_force = -EngineTorqueNm(p, p->engine_idle_rpm) * s->brake * gear_ratio * p->final_drive * p->drivetrain_efficiency / wheel_radius * 0.6f;
    }

    float drive_f = 0.0f;
    float drive_r = 0.0f;

    if (p->drive_type == CAR_FWD) {
        drive_f = wheel_force;
    } else if (p->drive_type == CAR_RWD) {
        drive_r = wheel_force;
    } else {
        float split = Clampf(p->torque_split_front, 0.0f, 1.0f);
        drive_f = wheel_force * split;
        drive_r = wheel_force * (1.0f - split);
    }

    drive_f = Clampf(drive_f, -max_long_f, max_long_f);
    drive_r = Clampf(drive_r, -max_long_r, max_long_r);

    float brake_f_mag = s->brake * p->brake_torque_front_nm / wheel_radius;
    float brake_r_mag = s->brake * p->brake_torque_rear_nm / wheel_radius;

    brake_r_mag += s->handbrake * p->brake_torque_rear_nm * p->handbrake_brake_scale / wheel_radius;

    if (want_reverse) {
        brake_f_mag = 0.0f;
        brake_r_mag = 0.0f;
    }

    brake_f_mag = fminf(brake_f_mag, max_long_f);
    brake_r_mag = fminf(brake_r_mag, max_long_r);

    float sign_v = 0.0f;
    if (v_long > 0.2f) sign_v = 1.0f;
    else if (v_long < -0.2f) sign_v = -1.0f;

    float brake_f_signed = -sign_v * brake_f_mag;
    float brake_r_signed = -sign_v * brake_r_mag;

    float engine_brake_f = 0.0f;
    float engine_brake_r = 0.0f;

    if (s->throttle < 0.05f && !want_reverse && fabsf(v_long) > 0.3f) {
        float engine_brake_mag = EngineTorqueNm(p, s->rpm) * p->engine_brake_scale * gear_ratio * p->final_drive * p->drivetrain_efficiency / wheel_radius;
        float engine_sign = (v_long > 0.0f) ? -1.0f : 1.0f;

        if (p->drive_type == CAR_FWD) {
            engine_brake_f = engine_sign * engine_brake_mag;
        } else if (p->drive_type == CAR_RWD) {
            engine_brake_r = engine_sign * engine_brake_mag;
        } else {
            float split = Clampf(p->torque_split_front, 0.0f, 1.0f);
            engine_brake_f = engine_sign * engine_brake_mag * split;
            engine_brake_r = engine_sign * engine_brake_mag * (1.0f - split);
        }
    }

    float long_f = drive_f + engine_brake_f + brake_f_signed;
    float long_r = drive_r + engine_brake_r + brake_r_signed;

    long_f = Clampf(long_f, -max_long_f, max_long_f);
    long_r = Clampf(long_r, -max_long_r, max_long_r);

    float max_lat_f = sqrtf(fmaxf(0.0f, (mu_f * load_f) * (mu_f * load_f) - long_f * long_f));
    float max_lat_r = sqrtf(fmaxf(0.0f, (mu_r * load_r) * (mu_r * load_r) - long_r * long_r));

    float a = wheelbase * (1.0f - p->weight_front);
    float b = wheelbase * p->weight_front;

    float v_long_slip = fmaxf(fabsf(v_long), p->low_speed_threshold_mps);

    float alpha_f = atan2f(v_lat + s->yaw_rate_radps * a, v_long_slip) - s->steer_rad;
    float alpha_r = atan2f(v_lat - s->yaw_rate_radps * b, v_long_slip);

    if (v_long < 0.0f) {
        alpha_f = -alpha_f;
        alpha_r = -alpha_r;
    }

    float C_f = p->cornering_front_n_rad * load_scale_f;
    float C_r = p->cornering_rear_n_rad * load_scale_r * rear_hand_scale;

    float low_speed_factor = Clampf(speed / p->low_speed_threshold_mps, 0.0f, 1.0f);

    float F_lat_f = -C_f * alpha_f;
    F_lat_f = Clampf(F_lat_f, -max_lat_f, max_lat_f);
    F_lat_f *= low_speed_factor;

    float F_lat_r = -C_r * alpha_r;
    F_lat_r = Clampf(F_lat_r, -max_lat_r, max_lat_r);
    F_lat_r *= low_speed_factor;

    float drag = p->drag_n_per_mps2 * v_long * fabsf(v_long);

    float rolling = 0.0f;
    if (fabsf(v_long) > 0.05f) {
        rolling = p->rolling_resistance * mass * g * ((v_long > 0.0f) ? 1.0f : -1.0f);
    }

    float F_long = long_f + long_r - drag - rolling;
    float F_lat = F_lat_f + F_lat_r;

    float accel_long = F_long / mass;
    float accel_lat = F_lat / mass;

    s->accel_long_mps2 = accel_long;
    s->accel_lat_mps2 = accel_lat;

    float acc_x = fwd_x * accel_long + right_x * accel_lat;
    float acc_z = fwd_z * accel_long + right_z * accel_lat;

    s->vel_x += acc_x * dt;
    s->vel_z += acc_z * dt;

    float yaw_moment = F_lat_f * a - F_lat_r * b;

    s->yaw_rate_radps += (yaw_moment / inertia) * dt;
    s->yaw_rate_radps -= s->yaw_rate_radps * p->yaw_damping * dt;
    s->yaw_rad += s->yaw_rate_radps * dt;

    s->pos.x += s->vel_x * dt;
    s->pos.z += s->vel_z * dt;

    float new_speed = sqrtf(s->vel_x * s->vel_x + s->vel_z * s->vel_z);

    if (new_speed < 0.05f && s->throttle < 0.01f && s->brake < 0.01f) {
        s->vel_x = 0.0f;
        s->vel_z = 0.0f;
        new_speed = 0.0f;
    }

    sy = sinf(s->yaw_rad);
    cy = cosf(s->yaw_rad);

    s->v_long_mps = s->vel_x * sy + s->vel_z * cy;
    s->v_lat_mps = s->vel_x * cy - s->vel_z * sy;

    float wheel_rps = fabsf(s->v_long_mps) / (2.0f * CAR_PI * wheel_radius);
    float engine_rps = wheel_rps * gear_ratio * p->final_drive;

    s->rpm = engine_rps * 60.0f;

    if (s->rpm < p->engine_idle_rpm) s->rpm = p->engine_idle_rpm;
    if (s->rpm > p->engine_max_rpm) s->rpm = p->engine_max_rpm;

    s->shift_timer -= dt;

    if (s->shift_timer <= 0.0f && p->gear_count > 1) {
        float rpm_pct = s->rpm / fmaxf(p->engine_max_rpm, 1.0f);

        if (s->gear < p->gear_count - 1 && rpm_pct > 0.90f) {
            s->gear++;
            s->shift_timer = p->shift_up_delay_s;
        } else if (s->gear > 0 && rpm_pct < 0.35f && fabsf(s->v_long_mps) > 1.0f) {
            s->gear--;
            s->shift_timer = p->shift_down_delay_s;
        }
    }

    float pitch_stiff = (p->spring_front_n_m + p->spring_rear_n_m) * wheelbase * wheelbase * 0.5f;
    float target_pitch = -(mass * s->accel_long_mps2 * p->cg_height_m) / fmaxf(pitch_stiff, 1.0f);

    float roll_stiff = (p->spring_front_n_m + p->spring_rear_n_m) * track * track * 0.5f;
    float target_roll = (mass * s->accel_lat_mps2 * p->cg_height_m) / fmaxf(roll_stiff, 1.0f);

    float pitch_time = p->damping_front_n_s_m / fmaxf(p->spring_front_n_m, 1.0f);
    float roll_time = (p->damping_front_n_s_m + p->damping_rear_n_s_m) /
                      fmaxf(p->spring_front_n_m + p->spring_rear_n_m, 1.0f);

    float pitch_alpha = Clampf(dt / fmaxf(pitch_time, 0.02f), 0.0f, 1.0f);
    float roll_alpha = Clampf(dt / fmaxf(roll_time, 0.02f), 0.0f, 1.0f);

    s->pitch_rad += (target_pitch - s->pitch_rad) * pitch_alpha;
    s->roll_rad += (target_roll - s->roll_rad) * roll_alpha;

    s->load_front_n = load_f;
    s->load_rear_n = load_r;

    s->slip_front_rad = alpha_f;
    s->slip_rear_rad = alpha_r;

    s->force_front_n = F_lat_f;
    s->force_rear_n = F_lat_r;

    s->drive_force_n = drive_f + drive_r;
    s->brake_force_n = brake_f_mag + brake_r_mag;
}
EOF

# ============================================================
# main.c
# ============================================================
cat > main.c << 'EOF'
#include "raylib.h"
#include "rlgl.h"

#include "car.h"
#include "car_data.h"
#include "car_sim.h"

#include <math.h>
#include <stdio.h>

#define MAX_CONES 128

static Vector3 cones[MAX_CONES];
static int coneCount = 0;

static void AddCone(float x, float z) {
    if (coneCount < MAX_CONES) {
        cones[coneCount] = (Vector3){x, 0.0f, z};
        coneCount++;
    }
}

static void InitLabTrack(void) {
    coneCount = 0;

    for (float z = 0.0f; z <= 100.0f; z += 10.0f) {
        AddCone(-4.0f, z);
        AddCone(4.0f, z);
    }

    int i = 0;
    for (float z = 120.0f; z <= 200.0f; z += 15.0f) {
        float x = (i % 2 == 0) ? -5.0f : 5.0f;
        AddCone(x, z);
        i++;
    }

    float center_z = 260.0f;
    float radius = 20.0f;

    for (int k = 0; k < 16; k++) {
        float ang = (float)k / 16.0f * CAR_PI * 2.0f;
        AddCone(sinf(ang) * radius, center_z + cosf(ang) * radius);
    }
}

static void DrawLabTrack(void) {
    DrawCube((Vector3){0.0f, -0.5f, 100.0f}, 300.0f, 1.0f, 500.0f, (Color){35, 35, 35, 255});

    for (float x = -60.0f; x <= 60.0f; x += 20.0f) {
        DrawLine3D((Vector3){x, 0.02f, -60.0f}, (Vector3){x, 0.02f, 300.0f}, Fade(WHITE, 0.12f));
    }

    for (float z = -60.0f; z <= 300.0f; z += 20.0f) {
        DrawLine3D((Vector3){-60.0f, 0.02f, z}, (Vector3){60.0f, 0.02f, z}, Fade(WHITE, 0.12f));
    }

    for (int i = 0; i < coneCount; i++) {
        DrawCube((Vector3){cones[i].x, 0.25f, cones[i].z}, 0.45f, 0.5f, 0.45f, ORANGE);
        DrawCubeWires((Vector3){cones[i].x, 0.25f, cones[i].z}, 0.45f, 0.5f, 0.45f, BLACK);
    }
}

static void DrawCarPrototype(const CarState *s) {
    rlPushMatrix();

    rlTranslatef(s->pos.x, s->pos.y, s->pos.z);
    rlRotatef(s->yaw_rad * CAR_RAD2DEG, 0.0f, 1.0f, 0.0f);
    rlRotatef(s->roll_rad * CAR_RAD2DEG, 0.0f, 0.0f, 1.0f);
    rlRotatef(s->pitch_rad * CAR_RAD2DEG, 1.0f, 0.0f, 0.0f);

    DrawCube((Vector3){0.0f, 0.35f, 0.0f}, 1.6f, 0.4f, 3.2f, RED);
    DrawCubeWires((Vector3){0.0f, 0.35f, 0.0f}, 1.6f, 0.4f, 3.2f, MAROON);

    DrawCube((Vector3){0.0f, 0.70f, -0.5f}, 1.3f, 0.3f, 1.4f, DARKBLUE);
    DrawCubeWires((Vector3){0.0f, 0.70f, -0.5f}, 1.3f, 0.3f, 1.4f, BLUE);

    DrawCube((Vector3){-0.9f, 0.25f, -1.0f}, 0.2f, 0.5f, 0.5f, BLACK);
    DrawCube((Vector3){ 0.9f, 0.25f, -1.0f}, 0.2f, 0.5f, 0.5f, BLACK);
    DrawCube((Vector3){-0.9f, 0.25f,  1.0f}, 0.2f, 0.5f, 0.5f, BLACK);
    DrawCube((Vector3){ 0.9f, 0.25f,  1.0f}, 0.2f, 0.5f, 0.5f, BLACK);

    rlPopMatrix();
}

static void DrawHUD(const CarState *s, const CarParams *p, bool dataLoaded) {
    float speedKmh = sqrtf(s->vel_x * s->vel_x + s->vel_z * s->vel_z) * 3.6f;

    const char *drive = "RWD";
    if (p->drive_type == CAR_FWD) drive = "FWD";
    else if (p->drive_type == CAR_AWD) drive = "AWD";

    DrawRectangle(8, 8, 430, 190, Fade(BLACK, 0.65f));
    DrawRectangleLines(8, 8, 430, 190, RED);

    int y = 18;
    int lh = 18;

    DrawText(TextFormat("Data: %s", dataLoaded ? "car.ini OK" : "defaults"), 18, y, 12, GOLD);
    y += lh;

    DrawText(TextFormat("Speed: %.0f km/h | Long: %.1f m/s | Lat: %.1f m/s",
                        speedKmh, s->v_long_mps, s->v_lat_mps), 18, y, 12, RAYWHITE);
    y += lh;

    DrawText(TextFormat("Drive: %s | Mass: %.0f kg | Gear: %d | RPM: %.0f",
                        drive, p->mass_kg, s->gear + 1, s->rpm), 18, y, 12, RAYWHITE);
    y += lh;

    DrawText(TextFormat("Slip F: %+.1f deg | Slip R: %+.1f deg",
                        s->slip_front_rad * CAR_RAD2DEG,
                        s->slip_rear_rad * CAR_RAD2DEG), 18, y, 12, YELLOW);
    y += lh;

    DrawText(TextFormat("Yaw rate: %+.1f deg/s | Steer: %+.1f deg",
                        s->yaw_rate_radps * CAR_RAD2DEG,
                        s->steer_rad * CAR_RAD2DEG), 18, y, 12, SKYBLUE);
    y += lh;

    DrawText(TextFormat("Load F: %.0f N | Load R: %.0f N",
                        s->load_front_n, s->load_rear_n), 18, y, 12, LIME);
    y += lh;

    DrawText(TextFormat("LatF F: %.0f N | LatF R: %.0f N",
                        s->force_front_n, s->force_rear_n), 18, y, 12, ORANGE);
    y += lh;

    DrawText("[WASD] Drive | [SPACE] Handbrake | [1/2/3] FWD/RWD/AWD | [R] Reset | [ESC] Exit",
             18, y, 12, LIGHTGRAY);
}

int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(1024, 600, "V.E.I.N. Car Prototype");
    SetTargetFPS(85);

    CarParams params;
    bool dataLoaded = CarDataLoad("car.ini", &params);

    CarState state;
    CarSimReset(&state, &params);

    InitLabTrack();

    float accumulator = 0.0f;

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt > 0.1f) dt = 0.1f;

        if (IsKeyPressed(KEY_R)) {
            CarSimReset(&state, &params);
        }

        if (IsKeyPressed(KEY_ONE)) params.drive_type = CAR_FWD;
        if (IsKeyPressed(KEY_TWO)) params.drive_type = CAR_RWD;
        if (IsKeyPressed(KEY_THREE)) params.drive_type = CAR_AWD;

        CarInput input = {0};
        input.throttle = IsKeyDown(KEY_W) ? 1.0f : 0.0f;
        input.brake = IsKeyDown(KEY_S) ? 1.0f : 0.0f;
        input.steer = (IsKeyDown(KEY_D) ? 1.0f : 0.0f) - (IsKeyDown(KEY_A) ? 1.0f : 0.0f);
        input.handbrake = IsKeyDown(KEY_SPACE);

        float fixedDt = 1.0f / (float)params.sim_hz;

        accumulator += dt;

        int steps = 0;
        while (accumulator >= fixedDt && steps < 8) {
            CarSimUpdate(&state, &params, &input, fixedDt);
            accumulator -= fixedDt;
            steps++;
        }

        if (steps == 8) accumulator = 0.0f;

        float speedLen = sqrtf(state.vel_x * state.vel_x + state.vel_z * state.vel_z);
        float camDist = 6.5f + speedLen * 0.05f;

        Camera3D camera = {0};
        camera.position = (Vector3){
            state.pos.x - sinf(state.yaw_rad) * camDist,
            3.5f,
            state.pos.z - cosf(state.yaw_rad) * camDist
        };
        camera.target = (Vector3){state.pos.x, state.pos.y + 0.5f, state.pos.z};
        camera.up = (Vector3){0.0f, 1.0f, 0.0f};
        camera.fovy = 60.0f;
        camera.projection = CAMERA_PERSPECTIVE;

        BeginDrawing();
        ClearBackground((Color){20, 20, 25, 255});

        BeginMode3D(camera);
        DrawLabTrack();
        DrawCarPrototype(&state);
        EndMode3D();

        DrawHUD(&state, &params, dataLoaded);

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
EOF

# ============================================================
# car.ini
# ============================================================
cat > car.ini << 'EOF'
[meta]
sim_hz=120
drive_type=RWD

[world]
gravity_mps2=9.81

[sim]
drivetrain_efficiency=0.90
engine_brake_scale=0.12
low_speed_threshold_mps=1.5
yaw_damping=0.15

[input]
throttle_rate=6.0
brake_rate=8.0
handbrake_rate=8.0
steer_speed_fade=0.035

[vehicle]
mass_kg=950
wheelbase_m=2.40
weight_front=0.53
cg_height_m=0.50
track_m=1.45
inertia_yaw_kg_m2=1300
max_steer_deg=32
steer_rate=4.5

[tires]
mu=1.05
cornering_front_n_rad=52000
cornering_rear_n_rad=56000
load_sensitivity=0.85
handbrake_rear_grip_loss=0.75

[suspension]
spring_front_n_m=22000
spring_rear_n_m=20000
damping_front_n_s_m=3500
damping_rear_n_s_m=3200

[brakes]
brake_torque_front_nm=900
brake_torque_rear_nm=700
handbrake_brake_scale=1.5

[engine]
idle_rpm=1100
max_rpm=7500
torque_curve_rpm=1500,3000,5000,6500,7500
torque_curve_nm=70,100,125,140,135

[transmission]
gear_count=5
gear_ratios=3.2,2.1,1.5,1.2,1.0
final_drive=4.1
wheel_radius_m=0.30
torque_split_front=0.5
shift_up_delay_s=0.25
shift_down_delay_s=0.20

[aero]
drag_n_per_mps2=0.45
rolling_resistance=0.015
EOF

# ============================================================
# Compilación
# ============================================================
RAYLIB_STATIC="${RAYLIB_STATIC:-/usr/local/lib/libraylib.a}"

if [ -f "$RAYLIB_STATIC" ]; then
    LIBS="$RAYLIB_STATIC -lGL -lm -lpthread -ldl -lrt -lX11 -lXcursor -lXinerama -lXrandr"
else
    LIBS="-L/usr/local/lib -lraylib -lm"
fi

cc -std=c99 -O2 -I/usr/local/include main.c car_data.c car_sim.c -o car_prototype $LIBS

echo "[OK] Prototipo creado."
echo "Ejecuta:"
echo "  cd $DIR"
echo "  ./car_prototype"
