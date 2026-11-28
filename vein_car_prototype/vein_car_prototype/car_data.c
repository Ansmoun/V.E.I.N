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
