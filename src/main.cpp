
#include "raylib.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#include <cmath>
#include <cstdlib>

constexpr int SCREEN_WIDTH = 1280;
constexpr int SCREEN_HEIGHT = 720;

constexpr int MAX_PARTICLES = 450;
constexpr int STAR_COUNT = 100;

struct Particle
{
    Vector3 position;
    Vector3 velocity;
    float life;
    float maxLife;
    Color color;
    bool active;
};

struct Star
{
    Vector3 position;
    float size;
};

static Camera3D camera = {};
static Particle particles[MAX_PARTICLES] = {};
static Star stars[STAR_COUNT] = {};

static float elapsed = 0.0f;
static float nextFirework = 0.0f;

// 5 x 7 bitmap digits
const int DIGITS[10][7] =
{
    {31, 17, 17, 17, 17, 17, 31}, // 0
    {4, 12, 4, 4, 4, 4, 14},      // 1
    {31, 1, 1, 31, 16, 16, 31},   // 2
    {31, 1, 1, 15, 1, 1, 31},     // 3
    {17, 17, 17, 31, 1, 1, 1},    // 4
    {31, 16, 16, 31, 1, 1, 31},   // 5
    {31, 16, 16, 31, 17, 17, 31}, // 6
    {31, 1, 2, 4, 8, 8, 8},       // 7
    {31, 17, 17, 31, 17, 17, 31}, // 8
    {31, 17, 17, 31, 1, 1, 31}    // 9
};

void InitializeStars()
{
    for (int i = 0; i < STAR_COUNT; i++)
    {
        stars[i].position = {
            (float)GetRandomValue(-15, 15),
            (float)GetRandomValue(-5, 12),
            (float)GetRandomValue(-10, -2)
        };

        stars[i].size = GetRandomValue(2, 5) / 100.0f;
    }
}

void InitializeCamera()
{
    camera.position = { 0.0f, 3.0f, 13.0f };
    camera.target = { 0.0f, 1.0f, 0.0f };
    camera.up = { 0.0f, 1.0f, 0.0f };
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
}

void DrawDigit3D(int digit, float offsetX)
{
    const float cell = 0.24f;
    const float depth = 0.22f;

    for (int row = 0; row < 7; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (DIGITS[digit][row] & (1 << (4 - col)))
            {
                float x = offsetX + col * cell;
                float y = 3.0f - row * cell;

                Vector3 position = {
                    x, y, 0.0f
                };

                DrawCube(
                    position,
                    cell * 0.92f,
                    cell * 0.92f,
                    depth,
                    GOLD
                );

                DrawCubeWires(
                    position,
                    cell * 0.92f,
                    cell * 0.92f,
                    depth,
                    YELLOW
                );
            }
        }
    }
}

void DrawYear()
{
    const int year[] = { 2, 0, 2, 7 };

    for (int i = 0; i < 4; i++)
    {
        DrawDigit3D(year[i], -2.65f + i * 1.55f);
    }
}

void CreateFirework()
{
    const Color colors[] = {
        GOLD,
        ORANGE,
        SKYBLUE,
        PINK,
        RED,
        LIME
    };

    Vector3 center = {
        (float)GetRandomValue(-6, 6),
        (float)GetRandomValue(4, 9),
        (float)GetRandomValue(-2, 2)
    };

    Color color = colors[GetRandomValue(0, 5)];

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (!particles[i].active)
        {
            float angle =
                GetRandomValue(0, 628) / 100.0f;

            float elevation =
                GetRandomValue(-100, 100) / 100.0f;

            float speed =
                GetRandomValue(20, 65) / 10.0f;

            particles[i].position = center;

            particles[i].velocity = {
                cosf(angle) * speed,
                elevation * speed,
                sinf(angle) * speed
            };

            particles[i].life = 2.0f;
            particles[i].maxLife = 2.0f;
            particles[i].color = color;
            particles[i].active = true;
        }
    }
}

void UpdateFireworks(float delta)
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (particles[i].active)
        {
            Particle& p = particles[i];

            p.position.x += p.velocity.x * delta;
            p.position.y += p.velocity.y * delta;
            p.position.z += p.velocity.z * delta;

            p.velocity.y -= 2.5f * delta;

            p.life -= delta;

            if (p.life <= 0.0f)
            {
                p.active = false;
            }
        }
    }

    if (elapsed >= nextFirework)
    {
        CreateFirework();
        nextFirework = elapsed + 1.5f;
    }
}

void DrawFireworks()
{
    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        const Particle& p = particles[i];

        if (p.active)
        {
            float alpha = p.life / p.maxLife;

            Color color = p.color;
            color.a = (unsigned char)(255 * alpha);

            DrawSphere(
                p.position,
                0.055f,
                color
            );
        }
    }
}

void DrawStars()
{
    for (int i = 0; i < STAR_COUNT; i++)
    {
        DrawSphere(
            stars[i].position,
            stars[i].size,
            WHITE
        );
    }
}

void Initialize()
{
    InitWindow(
        SCREEN_WIDTH,
        SCREEN_HEIGHT,
        "Happy New Year 2027"
    );

    SetTargetFPS(60);

    InitializeCamera();
    InitializeStars();
}

void UpdateDrawFrame()
{
    float delta = GetFrameTime();
    elapsed += delta;

    camera.position.x = sinf(elapsed * 0.25f) * 2.0f;
    camera.target.x = sinf(elapsed * 0.25f) * 0.4f;

    UpdateFireworks(delta);

    BeginDrawing();

    ClearBackground(Color{ 5, 5, 20, 255 });

    BeginMode3D(camera);

    DrawStars();

    DrawGrid(30, 1.0f);

    DrawYear();

    DrawFireworks();

    EndMode3D();

    DrawText(
        "HAPPY NEW YEAR",
        405, 570, 48, GOLD
    );

    DrawText(
        "2027",
        560, 630, 45, YELLOW
    );

    DrawFPS(10, 10);

    EndDrawing();
}

int main()
{
    Initialize();

#if defined(PLATFORM_WEB)

    // Browser controls the rendering loop.
    emscripten_set_main_loop(
        UpdateDrawFrame,
        0,
        1
    );

#else

    while (!WindowShouldClose())
    {
        UpdateDrawFrame();
    }

    CloseWindow();

#endif

    return 0;
}