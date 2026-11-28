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
