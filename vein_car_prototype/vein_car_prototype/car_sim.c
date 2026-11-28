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
