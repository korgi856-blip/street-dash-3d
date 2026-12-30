#include "raylib.h"
#include <math.h>

enum GameState { MENU, SKINS, PLAYING, GAMEOVER };

struct Obstacle {
    float z;
    int lane;
    int type; // 0: низкий барьер (прыгать), 1: высокий лазер (подкат), 2: кибер-блок (оббегать)
    bool active;
};

struct Coin {
    float z;
    int lane;
    bool active;
};

int main() {
    InitWindow(0, 0, "Cyber Dash 3D");
    SetTargetFPS(60);

    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    Camera3D camera = { 0 };
    camera.position = (Vector3){ 0.0f, 5.2f, 8.5f };
    camera.target = (Vector3){ 0.0f, 1.2f, -6.0f };
    camera.up = (Vector3){ 0.0f, 1.0f, 0.0f };
    camera.fovy = 52.0f;
    camera.projection = CAMERA_PERSPECTIVE;

    GameState state = MENU;

    // Скины: 0 - Неон-Кот, 1 - Кибер-Самурай, 2 - Золотой Фантом, 3 - Плазма-Ниндзя
    int currentSkin = 0;
    const char* skinNames[4] = { "NEON RUNNER", "CYBER SAMURAI", "GOLD PHANTOM", "PLASMA NINJA" };
    Color skinBodyColors[4] = { { 0, 230, 255, 255 }, { 255, 45, 85, 255 }, { 255, 200, 0, 255 }, { 180, 0, 255, 255 } };
    Color skinTrimColors[4] = { WHITE, BLACK, { 40, 40, 40, 255 }, { 0, 255, 170, 255 } };

    int lane = 0;
    float playerX = 0.0f;
    float playerY = 0.7f;
    float velY = 0.0f;
    bool isGrounded = true;
    float slideTimer = 0.0f;
    float runCycle = 0.0f;

    float speed = 20.0f;
    float distance = 0.0f;
    int crystals = 0;
    int bestScore = 0;

    Obstacle obstacles[6] = { 0 };
    Coin coins[12] = { 0 };
    float spawnTimer = 0.0f;

    Vector2 touchStart = { 0 };

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        sw = GetScreenWidth();
        sh = GetScreenHeight();

        // Обработка нажатий и свайпов
        if (state == MENU) {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 tap = GetMousePosition();
                if (tap.y > sh * 0.45f && tap.y < sh * 0.58f) {
                    // Старт игры
                    lane = 0; playerX = 0.0f; playerY = 0.7f; velY = 0.0f;
                    isGrounded = true; slideTimer = 0.0f; speed = 20.0f;
                    distance = 0.0f; crystals = 0;
                    for (int i = 0; i < 6; i++) obstacles[i].active = false;
                    for (int i = 0; i < 12; i++) coins[i].active = false;
                    state = PLAYING;
                } else if (tap.y >= sh * 0.60f && tap.y < sh * 0.73f) {
                    state = SKINS;
                }
            }
        } else if (state == SKINS) {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                Vector2 tap = GetMousePosition();
                if (tap.y > sh * 0.75f) {
                    state = MENU;
                } else {
                    currentSkin = (currentSkin + 1) % 4;
                }
            }
        } else if (state == PLAYING) {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                touchStart = GetMousePosition();
            }
            if (IsMouseButtonReleased(MOUSE_LEFT_BUTTON)) {
                Vector2 touchEnd = GetMousePosition();
                float dx = touchEnd.x - touchStart.x;
                float dy = touchEnd.y - touchStart.y;

                if (fabsf(dx) > fabsf(dy) && fabsf(dx) > 35.0f) {
                    if (dx > 0 && lane < 1) lane++;
                    else if (dx < 0 && lane > -1) lane--;
                } else if (fabsf(dy) > 35.0f) {
                    if (dy < 0 && isGrounded) {
                        velY = 13.5f;
                        isGrounded = false;
                        slideTimer = 0.0f;
                    } else if (dy > 0) {
                        slideTimer = 0.65f;
                        if (!isGrounded) velY = -18.0f;
                    }
                }
            }

            // Движение игрока
            float targetX = lane * 2.6f;
            playerX += (targetX - playerX) * 14.0f * dt;
            runCycle += speed * 0.5f * dt;

            if (slideTimer > 0.0f) slideTimer -= dt;

            if (!isGrounded) {
                playerY += velY * dt;
                velY -= 36.0f * dt;
                if (playerY <= 0.7f) {
                    playerY = 0.7f;
                    velY = 0.0f;
                    isGrounded = true;
                }
            }

            // Ускорение и дистанция
            speed += 0.35f * dt;
            distance += speed * dt;

            // Генерация препятствий и кристаллов
            spawnTimer -= dt;
            if (spawnTimer <= 0.0f) {
                spawnTimer = 1.15f - (speed * 0.01f);
                if (spawnTimer < 0.55f) spawnTimer = 0.55f;

                int obsLane = GetRandomValue(-1, 1);
                for (int i = 0; i < 6; i++) {
                    if (!obstacles[i].active) {
                        obstacles[i].active = true;
                        obstacles[i].z = -55.0f;
                        obstacles[i].lane = obsLane;
                        obstacles[i].type = GetRandomValue(0, 2);
                        break;
                    }
                }

                // Спавн ряда энерго-кристаллов на свободной полосе
                int coinLane = (obsLane == 0) ? 1 : 0;
                for (int c = 0; c < 3; c++) {
                    for (int i = 0; i < 12; i++) {
                        if (!coins[i].active) {
                            coins[i].active = true;
                            coins[i].z = -55.0f - (c * 3.0f);
                            coins[i].lane = coinLane;
                            break;
                        }
                    }
                }
            }

            // Обновление препятствий и столкновения
            float playerHeight = (slideTimer > 0.0f) ? 0.6f : 1.4f;
            float playerBottom = playerY - 0.7f;
            float playerTop = playerBottom + playerHeight;

            for (int i = 0; i < 6; i++) {
                if (!obstacles[i].active) continue;
                obstacles[i].z += speed * dt;
                if (obstacles[i].z > 12.0f) {
                    obstacles[i].active = false;
                    continue;
                }

                float ox = obstacles[i].lane * 2.6f;
                if (fabsf(obstacles[i].z) < 0.9f && fabsf(playerX - ox) < 0.95f) {
                    bool hit = false;
                    if (obstacles[i].type == 0 && playerBottom < 0.95f) hit = true; // Низкий барьер
                    if (obstacles[i].type == 1 && playerTop > 0.85f) hit = true;    // Высокий лазер (нужен подкат)
                    if (obstacles[i].type == 2) hit = true;                         // Сплошной блок

                    if (hit) {
                        int total = (int)distance + crystals * 10;
                        if (total > bestScore) bestScore = total;
                        state = GAMEOVER;
                    }
                }
            }

            // Сбор кристаллов
            for (int i = 0; i < 12; i++) {
                if (!coins[i].active) continue;
                coins[i].z += speed * dt;
                if (coins[i].z > 12.0f) {
                    coins[i].active = false;
                    continue;
                }
                float cx = coins[i].lane * 2.6f;
                if (fabsf(coins[i].z) < 1.1f && fabsf(playerX - cx) < 1.1f && playerY < 2.2f) {
                    coins[i].active = false;
                    crystals++;
                }
            }
        } else if (state == GAMEOVER) {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                state = MENU;
            }
        }

        // Отрисовка 3D-мира
        BeginDrawing();
        ClearBackground((Color){ 10, 12, 26, 255 }); // Глубокое ночное кибер-небо

        BeginMode3D(camera);
            // Неоновая трасса
            DrawPlane((Vector3){ 0.0f, 0.0f, -25.0f }, (Vector2){ 9.5f, 90.0f }, (Color){ 20, 24, 42, 255 });
            // Светящиеся неоновые полосы и бортики
            DrawCube((Vector3){ -4.6f, 0.2f, -25.0f }, 0.3f, 0.4f, 90.0f, (Color){ 0, 230, 255, 255 });
            DrawCube((Vector3){ 4.6f, 0.2f, -25.0f }, 0.3f, 0.4f, 90.0f, (Color){ 255, 0, 128, 255 });
            DrawCube((Vector3){ -1.3f, 0.02f, -25.0f }, 0.1f, 0.02f, 90.0f, (Color){ 60, 70, 120, 255 });
            DrawCube((Vector3){ 1.3f, 0.02f, -25.0f }, 0.1f, 0.02f, 90.0f, (Color){ 60, 70, 120, 255 });

            // Кибер-здания вдоль трассы
            for (int b = 0; b < 8; b++) {
                float bz = fmodf(distance * 0.8f + b * 12.0f, 90.0f) - 75.0f;
                DrawCube((Vector3){ -8.5f, 4.0f, bz }, 4.0f, 8.0f + (b % 3) * 3.0f, 5.0f, (Color){ 16, 20, 38, 255 });
                DrawCubeWires((Vector3){ -8.5f, 4.0f, bz }, 4.0f, 8.0f + (b % 3) * 3.0f, 5.0f, (Color){ 0, 150, 200, 120 });
                DrawCube((Vector3){ 8.5f, 4.0f, bz }, 4.0f, 9.0f + (b % 2) * 4.0f, 5.0f, (Color){ 16, 20, 38, 255 });
                DrawCubeWires((Vector3){ 8.5f, 4.0f, bz }, 4.0f, 9.0f + (b % 2) * 4.0f, 5.0f, (Color){ 200, 0, 120, 120 });
            }

            // Отрисовка персонажа (с учётом выбранного скина и подката)
            float bob = isGrounded && slideTimer <= 0.0f ? sinf(runCycle) * 0.12f : 0.0f;
            float pScaleY = (slideTimer > 0.0f) ? 0.45f : 1.0f;
            float pPosY = (slideTimer > 0.0f) ? 0.35f : (playerY + bob);

            // Тело бегуна
            DrawCube((Vector3){ playerX, pPosY, 0.0f }, 0.85f, 1.3f * pScaleY, 0.6f, skinBodyColors[currentSkin]);
            // Визор / неоновая вставка скина
            DrawCube((Vector3){ playerX, pPosY + 0.3f * pScaleY, -0.25f }, 0.7f, 0.25f * pScaleY, 0.2f, skinTrimColors[currentSkin]);
            // Светящийся реактивный след за спиной
            DrawCube((Vector3){ playerX, pPosY, 0.5f }, 0.3f, 0.3f * pScaleY, 0.8f, Fade(skinBodyColors[currentSkin], 0.5f));

            // Препятствия
            for (int i = 0; i < 6; i++) {
                if (!obstacles[i].active) continue;
                float ox = obstacles[i].lane * 2.6f;
                if (obstacles[i].type == 0) {
                    // Низкий барьер
                    DrawCube((Vector3){ ox, 0.5f, obstacles[i].z }, 2.0f, 1.0f, 0.6f, (Color){ 255, 60, 0, 255 });
                } else if (obstacles[i].type == 1) {
                    // Высокий лазерный луч (нужно проскользнуть снизу)
                    DrawCube((Vector3){ ox, 1.65f, obstacles[i].z }, 2.1f, 1.4f, 0.5f, (Color){ 255, 0, 80, 220 });
                    DrawCube((Vector3){ ox - 1.0f, 1.2f, obstacles[i].z }, 0.2f, 2.4f, 0.4f, GRAY);
                    DrawCube((Vector3){ ox + 1.0f, 1.2f, obstacles[i].z }, 0.2f, 2.4f, 0.4f, GRAY);
                } else {
                    // Сплошной кибер-поезд
                    DrawCube((Vector3){ ox, 1.3f, obstacles[i].z }, 2.0f, 2.6f, 3.8f, (Color){ 45, 50, 80, 255 });
                    DrawCubeWires((Vector3){ ox, 1.3f, obstacles[i].z }, 2.0f, 2.6f, 3.8f, (Color){ 255, 50, 50, 255 });
                }
            }

            // Энерго-кристаллы
            for (int i = 0; i < 12; i++) {
                if (!coins[i].active) continue;
                float cx = coins[i].lane * 2.6f;
                DrawSphere((Vector3){ cx, 0.9f + sinf(GetTime() * 5.0f + i) * 0.15f, coins[i].z }, 0.35f, (Color){ 0, 255, 180, 255 });
            }
        EndMode3D();

        // Интерфейс поверх игры
        if (state == MENU) {
            DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.45f));
            DrawText("CYBER DASH 3D", sw / 2 - MeasureText("CYBER DASH 3D", 54) / 2, sh * 0.22f, 54, (Color){ 0, 230, 255, 255 });
            DrawText(TextFormat("BEST: %d", bestScore), sw / 2 - MeasureText(TextFormat("BEST: %d", bestScore), 30) / 2, sh * 0.33f, 30, WHITE);

            DrawRectangle(sw * 0.15f, sh * 0.45f, sw * 0.7f, sh * 0.11f, (Color){ 0, 230, 255, 255 });
            DrawText("PLAY", sw / 2 - MeasureText("PLAY", 42) / 2, sh * 0.48f, 42, BLACK);

            DrawRectangle(sw * 0.15f, sh * 0.60f, sw * 0.7f, sh * 0.11f, (Color){ 255, 0, 128, 255 });
            DrawText("SKINS", sw / 2 - MeasureText("SKINS", 42) / 2, sh * 0.63f, 42, WHITE);
        } else if (state == SKINS) {
            DrawRectangle(0, 0, sw, sh * 0.35f, Fade(BLACK, 0.6f));
            DrawText("SELECT SKIN", sw / 2 - MeasureText("SELECT SKIN", 42) / 2, sh * 0.08f, 42, WHITE);
            DrawText(skinNames[currentSkin], sw / 2 - MeasureText(skinNames[currentSkin], 38) / 2, sh * 0.18f, 38, skinBodyColors[currentSkin]);
            DrawText("TAP SCREEN TO CHANGE", sw / 2 - MeasureText("TAP SCREEN TO CHANGE", 24) / 2, sh * 0.26f, 24, LIGHTGRAY);

            DrawRectangle(sw * 0.2f, sh * 0.78f, sw * 0.6f, sh * 0.1f, (Color){ 0, 230, 255, 255 });
            DrawText("DONE", sw / 2 - MeasureText("DONE", 38) / 2, sh * 0.81f, 38, BLACK);
        } else if (state == PLAYING) {
            DrawText(TextFormat("DIST: %dm", (int)distance), 30, 40, 36, WHITE);
            DrawText(TextFormat("ENERGY: %d", crystals), 30, 85, 36, (Color){ 0, 255, 180, 255 });
        } else if (state == GAMEOVER) {
            DrawRectangle(0, 0, sw, sh, Fade(BLACK, 0.7f));
            DrawText("SYSTEM CRASHED", sw / 2 - MeasureText("SYSTEM CRASHED", 46) / 2, sh * 0.32f, 46, (Color){ 255, 45, 85, 255 });
            DrawText(TextFormat("SCORE: %d", (int)distance + crystals * 10), sw / 2 - MeasureText(TextFormat("SCORE: %d", (int)distance + crystals * 10), 38) / 2, sh * 0.44f, 38, WHITE);
            DrawText("TAP TO MENU", sw / 2 - MeasureText("TAP TO MENU", 32) / 2, sh * 0.58f, 32, (Color){ 0, 230, 255, 255 });
        }

        EndDrawing();
    }

    CloseWindow();
    return 0;
}
