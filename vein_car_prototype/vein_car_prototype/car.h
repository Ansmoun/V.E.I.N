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
