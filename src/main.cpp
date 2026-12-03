
#include "raylib.h"
#include "rlgl.h"

#if defined(PLATFORM_WEB)
#include <emscripten/emscripten.h>
#endif

#include <cmath>

constexpr int WIDTH = 1280;
constexpr int HEIGHT = 720;

constexpr int MAX_PARTICLES = 1000;
constexpr int MAX_ROCKETS = 8;
constexpr int STAR_COUNT = 180;
constexpr int MAX_CONFETTI = 180;

constexpr float PI_VALUE = 3.14159265f;
constexpr float COUNTDOWN_DURATION = 10.0f;
constexpr float FINALE_DURATION = 6.0f;

enum class FireworkPattern
{
    SPHERE,
    RING,
    STAR
};

struct Particle
{
    Vector3 position;
    Vector3 previousPosition;
    Vector3 velocity;
    float life;
    float maxLife;
    float size;
    Color color;
    bool active;
};

struct Rocket
{
    Vector3 position;
    float targetHeight;
    float speed;
    Color color;
    int paletteIndex;
    FireworkPattern pattern;
    bool active;
};

struct Star
{
    Vector3 position;
    float size;
    float phase;
};

struct Confetti
{
    Vector2 position;
    float speedY;
    float speedX;
    float rotation;
    float rotationSpeed;
    float size;
    Color color;
    bool active;
};

static Camera3D camera = {};

static Particle particles[MAX_PARTICLES] = {};
static Rocket rockets[MAX_ROCKETS] = {};
static Star stars[STAR_COUNT] = {};
static Confetti confetti[MAX_CONFETTI] = {};

static float elapsed = 0.0f;
static float nextLaunch = COUNTDOWN_DURATION;

static bool finaleStarted = false;
static bool paused = false;

// Audio resources
static Sound rocketSound = {};
static Sound explosionSound = {};
static Music backgroundMusic = {};

static bool audioDeviceReady = false;
static bool rocketSoundReady = false;
static bool explosionSoundReady = false;
static bool backgroundMusicReady = false;

static bool audioEnabled = false;
static bool musicPaused = false;

static const Color FIREWORK_COLORS[] =
{
    GOLD,
    ORANGE,
    RED,
    PINK,
    SKYBLUE,
    LIME,
    VIOLET,
    YELLOW,
    MAGENTA,
    GREEN,
    WHITE,
    {0, 220, 255, 255}
};

constexpr int COLOR_COUNT = 12;

// 5 x 7 digit font
static const int DIGITS[10][7] =
{
    {31,17,17,17,17,17,31},
    {4,12,4,4,4,4,14},
    {31,1,1,31,16,16,31},
    {31,1,1,15,1,1,31},
    {17,17,17,31,1,1,1},
    {31,16,16,31,1,1,31},
    {31,16,16,31,17,17,31},
    {31,1,2,4,8,8,8},
    {31,17,17,31,17,17,31},
    {31,17,17,31,1,1,31}
};

// --------------------------------------------------
// CAMERA AND STARS
// --------------------------------------------------

void InitializeCamera()
{
    camera.position = {0.0f, 4.0f, 15.0f};
    camera.target = {0.0f, 2.0f, 0.0f};
    camera.up = {0.0f, 1.0f, 0.0f};
    camera.fovy = 45.0f;
    camera.projection = CAMERA_PERSPECTIVE;
}

void InitializeStars()
{
    for (int i = 0; i < STAR_COUNT; i++)
    {
        stars[i].position = {
            (float)GetRandomValue(-18, 18),
            (float)GetRandomValue(-4, 14),
            (float)GetRandomValue(-12, -5)
        };

        stars[i].size =
            GetRandomValue(2, 6) / 100.0f;

        stars[i].phase =
            GetRandomValue(0, 628) / 100.0f;
    }
}

// --------------------------------------------------
// RESPONSIVE UI
// --------------------------------------------------

float GetUiScale()
{
    float scale =
        (float)GetScreenWidth() / WIDTH;

    if (scale < 0.70f)
        scale = 0.70f;

    if (scale > 1.15f)
        scale = 1.15f;

    return scale;
}

int ScaleY(int virtualY)
{
    return (int)(
        (float)virtualY *
        GetScreenHeight() / HEIGHT
    );
}

void GetControlBounds(
    Rectangle& pauseButton,
    Rectangle& restartButton,
    Rectangle& fullscreenButton,
    Rectangle& soundButton
)
{
    float screenWidth = (float)GetScreenWidth();

    float margin = 10.0f;
    float gap = 6.0f;
    float height = 44.0f;

    if (screenWidth < 700.0f)
    {
        float buttonWidth =
            (screenWidth -
             2.0f * margin -
             3.0f * gap) / 4.0f;

        float y = 12.0f;

        pauseButton = {
            margin, y, buttonWidth, height
        };

        restartButton = {
            margin + buttonWidth + gap,
            y, buttonWidth, height
        };

        fullscreenButton = {
            margin + 2.0f * (buttonWidth + gap),
            y, buttonWidth, height
        };

        soundButton = {
            margin + 3.0f * (buttonWidth + gap),
            y, buttonWidth, height
        };
    }
    else
    {
        float y = 12.0f;

        soundButton = {
            screenWidth - 130.0f,
            y, 120.0f, height
        };

        fullscreenButton = {
            screenWidth - 265.0f,
            y, 125.0f, height
        };

        restartButton = {
            screenWidth - 375.0f,
            y, 100.0f, height
        };

        pauseButton = {
            screenWidth - 485.0f,
            y, 100.0f, height
        };
    }
}

// --------------------------------------------------
// AUDIO
// --------------------------------------------------

void InitializeAudio()
{
    InitAudioDevice();

    audioDeviceReady = IsAudioDeviceReady();

    if (!audioDeviceReady)
    {
        TraceLog(
            LOG_WARNING,
            "Audio device is not available"
        );

        return;
    }

    rocketSound =
        LoadSound("assets/audio/rocket.wav");

    explosionSound =
        LoadSound("assets/audio/explosion.wav");

    backgroundMusic =
        LoadMusicStream("assets/audio/background.wav");

    rocketSoundReady =
        rocketSound.frameCount > 0;

    explosionSoundReady =
        explosionSound.frameCount > 0;

    backgroundMusicReady =
        backgroundMusic.frameCount > 0;

    if (rocketSoundReady)
        SetSoundVolume(rocketSound, 0.45f);

    if (explosionSoundReady)
        SetSoundVolume(explosionSound, 0.65f);

    if (backgroundMusicReady)
        SetMusicVolume(backgroundMusic, 0.35f);

    TraceLog(
        LOG_INFO,
        "Audio device: %s",
        audioDeviceReady ? "Ready" : "Unavailable"
    );

    TraceLog(
        LOG_INFO,
        "Rocket sound: %s",
        rocketSoundReady ? "Loaded" : "Unavailable"
    );

    TraceLog(
        LOG_INFO,
        "Explosion sound: %s",
        explosionSoundReady ? "Loaded" : "Unavailable"
    );

    TraceLog(
        LOG_INFO,
        "Background music: %s",
        backgroundMusicReady ? "Loaded" : "Unavailable"
    );
}

void ToggleAudio()
{
    if (!audioDeviceReady)
        return;

    audioEnabled = !audioEnabled;

    if (audioEnabled)
    {
        if (backgroundMusicReady)
        {
            PlayMusicStream(backgroundMusic);
            musicPaused = false;
        }
    }
    else
    {
        if (backgroundMusicReady)
        {
            StopMusicStream(backgroundMusic);
            musicPaused = false;
        }
    }
}

// --------------------------------------------------
// 3D YEAR
// --------------------------------------------------

void DrawDigit3D(int digit, float offsetX)
{
    const float cell = 0.22f;
    const float depth = 0.42f;

    for (int row = 0; row < 7; row++)
    {
        for (int col = 0; col < 5; col++)
        {
            if (DIGITS[digit][row] & (1 << (4 - col)))
            {
                float x = offsetX + col * cell;
                float y = 3.35f - row * cell;

                Vector3 position = {
                    x, y, 0.0f
                };

                DrawCube(
                    position,
                    cell * 0.94f,
                    cell * 0.94f,
                    depth,
                    GOLD
                );

                Vector3 front = {
                    x,
                    y,
                    depth / 2.0f + 0.025f
                };

                DrawCube(
                    front,
                    cell * 0.84f,
                    cell * 0.84f,
                    0.05f,
                    YELLOW
                );

                DrawCubeWires(
                    position,
                    cell * 0.94f,
                    cell * 0.94f,
                    depth,
                    ORANGE
                );
            }
        }
    }
}

void DrawYear()
{
    const int year[] = {2, 0, 2, 7};

    const float cell = 0.22f;
    const float digitWidth = 5.0f * cell;
    const float spacing = 0.32f;

    float totalWidth =
        4.0f * digitWidth + 3.0f * spacing;

    float startX = -totalWidth / 2.0f;

    rlPushMatrix();

    rlTranslatef(0.0f, -2.69f, 0.0f);

    rlRotatef(
        sinf(elapsed * 0.65f) * 12.0f,
        0.0f, 0.0f, 1.0f
    );

    rlRotatef(
        elapsed * 22.0f,
        0.0f, 1.0f, 0.0f
    );

    rlTranslatef(0.0f, 2.69f, 0.0f);

    for (int i = 0; i < 4; i++)
    {
        DrawDigit3D(
            year[i],
            startX + i * (digitWidth + spacing)
        );
    }

    rlPopMatrix();
}

// --------------------------------------------------
// CONFETTI
// --------------------------------------------------

void LaunchConfetti()
{
    for (int i = 0; i < MAX_CONFETTI; i++)
    {
        Confetti& c = confetti[i];

        c.position = {
            (float)GetRandomValue(0, GetScreenWidth()),
            (float)GetRandomValue(-500, -20)
        };

        c.speedY =
            (float)GetRandomValue(100, 260) / 100.0f;

        c.speedX =
            (float)GetRandomValue(-100, 100) / 100.0f;

        c.rotation =
            (float)GetRandomValue(0, 360);

        c.rotationSpeed =
            (float)GetRandomValue(-180, 180);

        c.size =
            (float)GetRandomValue(4, 9);

        c.color =
            FIREWORK_COLORS[
                GetRandomValue(0, COLOR_COUNT - 1)
            ];

        c.active = true;
    }
}

void UpdateConfetti(float delta)
{
    for (int i = 0; i < MAX_CONFETTI; i++)
    {
        Confetti& c = confetti[i];

        if (!c.active)
            continue;

        c.position.y +=
            c.speedY * 100.0f * delta;

        c.position.x +=
            c.speedX * 65.0f * delta;

        c.rotation +=
            c.rotationSpeed * delta;

        if (c.position.y > GetScreenHeight() + 20)
        {
            c.active = false;
        }
    }
}

void DrawConfetti()
{
    for (int i = 0; i < MAX_CONFETTI; i++)
    {
        const Confetti& c = confetti[i];

        if (!c.active)
            continue;

        Rectangle destination = {
            c.position.x,
            c.position.y,
            c.size,
            c.size * 1.8f
        };

        Vector2 origin = {
            c.size / 2.0f,
            c.size * 0.9f
        };

        DrawRectanglePro(
            destination,
            origin,
            c.rotation,
            c.color
        );
    }
}

// --------------------------------------------------
// FIREWORKS
// --------------------------------------------------

void LaunchRocket()
{
    for (int i = 0; i < MAX_ROCKETS; i++)
    {
        if (!rockets[i].active)
        {
            Rocket& r = rockets[i];

            r.position = {
                (float)GetRandomValue(-7, 7),
                0.0f,
                (float)GetRandomValue(-3, 3)
            };

            r.targetHeight =
                (float)GetRandomValue(5, 10);

            r.speed =
                (float)GetRandomValue(65, 95) / 10.0f;

            r.paletteIndex =
                GetRandomValue(0, COLOR_COUNT - 1);

            r.color =
                FIREWORK_COLORS[r.paletteIndex];

            r.pattern = static_cast<FireworkPattern>(
                GetRandomValue(0, 2)
            );

            r.active = true;

            if (audioEnabled && rocketSoundReady)
            {
                PlaySound(rocketSound);
            }

            break;
        }
    }
}

void ExplodeFirework(
    Vector3 center,
    int paletteIndex,
    FireworkPattern pattern
)
{
    if (audioEnabled && explosionSoundReady)
    {
        PlaySound(explosionSound);
    }

    int created = 0;

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        if (particles[i].active)
            continue;

        float theta =
            GetRandomValue(0, 628) / 100.0f;

        float vertical =
            GetRandomValue(-100, 100) / 100.0f;

        if (pattern == FireworkPattern::RING)
        {
            vertical =
                GetRandomValue(-8, 8) / 100.0f;
        }
        else if (pattern == FireworkPattern::STAR)
        {
            float sector = PI_VALUE / 4.0f;

            theta =
                roundf(theta / sector) * sector
                + GetRandomValue(-12, 12) / 100.0f;

            vertical =
                GetRandomValue(-65, 65) / 100.0f;
        }

        float horizontal =
            sqrtf(1.0f - vertical * vertical);

        float speed =
            GetRandomValue(25, 75) / 10.0f;

        Particle& p = particles[i];

        p.position = center;
        p.previousPosition = center;

        p.velocity = {
            cosf(theta) * horizontal * speed,
            vertical * speed,
            sinf(theta) * horizontal * speed
        };

        p.life =
            GetRandomValue(18, 35) / 10.0f;

        p.maxLife = p.life;

        p.size =
            GetRandomValue(3, 9) / 100.0f;

        int colorIndex =
            (paletteIndex + created / 14) % COLOR_COUNT;

        p.color = FIREWORK_COLORS[colorIndex];

        p.active = true;

        created++;

        if (created >= 125)
            break;
    }
}

void StartGrandFinale()
{
    ExplodeFirework(
        {-4.5f, 7.0f, 0.0f},
        0,
        FireworkPattern::STAR
    );

    ExplodeFirework(
        {0.0f, 9.0f, -1.0f},
        7,
        FireworkPattern::RING
    );

    ExplodeFirework(
        {4.5f, 7.0f, 0.0f},
        4,
        FireworkPattern::SPHERE
    );

    LaunchConfetti();

    finaleStarted = true;
}

void RestartCelebration()
{
    elapsed = 0.0f;
    nextLaunch = COUNTDOWN_DURATION;

    finaleStarted = false;
    paused = false;

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        particles[i].active = false;
    }

    for (int i = 0; i < MAX_ROCKETS; i++)
    {
        rockets[i].active = false;
    }

    for (int i = 0; i < MAX_CONFETTI; i++)
    {
        confetti[i].active = false;
    }
}

void UpdateFireworks(float delta)
{
    if (elapsed >= COUNTDOWN_DURATION && !finaleStarted)
    {
        StartGrandFinale();
        nextLaunch = elapsed + 0.25f;
    }

    for (int i = 0; i < MAX_ROCKETS; i++)
    {
        Rocket& r = rockets[i];

        if (!r.active)
            continue;

        r.position.y += r.speed * delta;

        if (r.position.y >= r.targetHeight)
        {
            ExplodeFirework(
                r.position,
                r.paletteIndex,
                r.pattern
            );

            r.active = false;
        }
    }

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        Particle& p = particles[i];

        if (!p.active)
            continue;

        p.previousPosition = p.position;

        p.position.x += p.velocity.x * delta;
        p.position.y += p.velocity.y * delta;
        p.position.z += p.velocity.z * delta;

        p.velocity.y -= 2.8f * delta;

        p.velocity.x *= 0.99f;
        p.velocity.z *= 0.99f;

        p.life -= delta;

        if (p.life <= 0.0f)
        {
            p.active = false;
        }
    }

    if (elapsed >= COUNTDOWN_DURATION &&
        elapsed >= nextLaunch)
    {
        LaunchRocket();

        float interval;

        if (elapsed <
            COUNTDOWN_DURATION + FINALE_DURATION)
        {
            interval = 0.35f;
        }
        else
        {
            interval =
                GetRandomValue(8, 15) / 10.0f;
        }

        nextLaunch = elapsed + interval;
    }

    UpdateConfetti(delta);
}

// --------------------------------------------------
// DRAWING
// --------------------------------------------------

void DrawStars()
{
    for (int i = 0; i < STAR_COUNT; i++)
    {
        float brightness =
            0.5f + 0.5f * sinf(
                elapsed * 2.0f + stars[i].phase
            );

        unsigned char alpha =
            (unsigned char)(100 + brightness * 155);

        Color color = WHITE;
        color.a = alpha;

        DrawSphere(
            stars[i].position,
            stars[i].size,
            color
        );
    }
}

void DrawRockets()
{
    for (int i = 0; i < MAX_ROCKETS; i++)
    {
        if (!rockets[i].active)
            continue;

        Rocket& r = rockets[i];

        DrawSphere(
            r.position,
            0.12f,
            WHITE
        );

        Vector3 trail = r.position;
        trail.y -= 0.3f;

        DrawSphere(
            trail,
            0.08f,
            r.color
        );
    }
}

void DrawParticles()
{
    BeginBlendMode(BLEND_ADDITIVE);

    for (int i = 0; i < MAX_PARTICLES; i++)
    {
        const Particle& p = particles[i];

        if (!p.active)
            continue;

        float fade = p.life / p.maxLife;

        Color color = p.color;
        color.a = (unsigned char)(255.0f * fade);

        DrawLine3D(
            p.previousPosition,
            p.position,
            Fade(color, 0.55f)
        );

        DrawSphere(
            p.position,
            p.size * 2.5f,
            Fade(color, 0.20f)
        );

        DrawSphere(
            p.position,
            p.size,
            color
        );
    }

    EndBlendMode();
}

void DrawCenteredText(
    const char* message,
    int y,
    int fontSize,
    Color color
)
{
    float scale = GetUiScale();

    int actualFontSize =
        (int)(fontSize * scale);

    if (actualFontSize < 12)
        actualFontSize = 12;

    int textWidth =
        MeasureText(message, actualFontSize);

    DrawText(
        message,
        (GetScreenWidth() - textWidth) / 2,
        ScaleY(y),
        actualFontSize,
        color
    );
}

void DrawCountdown()
{
    if (elapsed < COUNTDOWN_DURATION)
    {
        int remaining =
            (int)ceilf(COUNTDOWN_DURATION - elapsed);

        DrawCenteredText(
            "GET READY!",
            200,
            30,
            SKYBLUE
        );

        DrawCenteredText(
            TextFormat("%d", remaining),
            245,
            100,
            GOLD
        );
    }
    else if (elapsed <
             COUNTDOWN_DURATION + 2.0f)
    {
        DrawCenteredText(
            "HAPPY NEW YEAR!",
            210,
            55,
            YELLOW
        );
    }
}

void DrawControlButton(
    Rectangle bounds,
    const char* label,
    Color color
)
{
    DrawRectangleRounded(
        bounds,
        0.25f,
        8,
        color
    );

    DrawRectangleLinesEx(
        bounds,
        2.0f,
        GOLD
    );

    int fontSize =
        bounds.width < 100.0f ? 11 : 16;

    int textWidth =
        MeasureText(label, fontSize);

    DrawText(
        label,
        (int)(
            bounds.x +
            (bounds.width - textWidth) / 2
        ),
        (int)(
            bounds.y +
            (bounds.height - fontSize) / 2
        ),
        fontSize,
        WHITE
    );
}

void DrawControls()
{
    Rectangle pauseButton;
    Rectangle restartButton;
    Rectangle fullscreenButton;
    Rectangle soundButton;

    GetControlBounds(
        pauseButton,
        restartButton,
        fullscreenButton,
        soundButton
    );

    bool compact = GetScreenWidth() < 700;

    DrawControlButton(
        pauseButton,
        paused ? "RESUME" : "PAUSE",
        DARKBLUE
    );

    DrawControlButton(
        restartButton,
        compact ? "RESET" : "RESTART",
        MAROON
    );

    DrawControlButton(
        fullscreenButton,
        compact ? "FULL" : "FULLSCREEN",
        DARKGREEN
    );

    DrawControlButton(
        soundButton,
        audioEnabled ? "SOUND ON" : "SOUND OFF",
        audioEnabled ? DARKGREEN : DARKGRAY
    );
}

// --------------------------------------------------
// INPUT CONTROLS
// --------------------------------------------------

void HandleControls()
{
    Rectangle pauseButton;
    Rectangle restartButton;
    Rectangle fullscreenButton;
    Rectangle soundButton;

    GetControlBounds(
        pauseButton,
        restartButton,
        fullscreenButton,
        soundButton
    );

    Vector2 mouse = GetMousePosition();

    if (IsKeyPressed(KEY_SPACE) ||
        IsKeyPressed(KEY_P))
    {
        paused = !paused;
    }

    if (IsKeyPressed(KEY_R))
    {
        RestartCelebration();
    }

    if (IsKeyPressed(KEY_F))
    {
        ToggleFullscreen();
    }

    if (IsKeyPressed(KEY_M))
    {
        ToggleAudio();
    }

    // Browser touch taps are handled as mouse clicks
    // by Raylib's HTML5 input backend.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        if (CheckCollisionPointRec(mouse, pauseButton))
        {
            paused = !paused;
        }
        else if (CheckCollisionPointRec(mouse, restartButton))
        {
            RestartCelebration();
        }
        else if (CheckCollisionPointRec(mouse, fullscreenButton))
        {
            ToggleFullscreen();
        }
        else if (CheckCollisionPointRec(mouse, soundButton))
        {
            ToggleAudio();
        }
    }
}

// --------------------------------------------------
// AUDIO UPDATE
// --------------------------------------------------

void UpdateAudio()
{
    if (!audioEnabled ||
        !audioDeviceReady ||
        !backgroundMusicReady)
    {
        return;
    }

    if (paused)
    {
        if (!musicPaused)
        {
            PauseMusicStream(backgroundMusic);
            musicPaused = true;
        }
    }
    else
    {
        if (musicPaused)
        {
            ResumeMusicStream(backgroundMusic);
            musicPaused = false;
        }

        UpdateMusicStream(backgroundMusic);
    }
}

// --------------------------------------------------
// MAIN DRAW FUNCTION
// --------------------------------------------------

void DrawCelebration()
{
    BeginMode3D(camera);

    DrawStars();
    DrawYear();
    DrawRockets();
    DrawParticles();

    EndMode3D();

    DrawConfetti();

    DrawCountdown();

    DrawCenteredText(
        "HAPPY NEW YEAR",
        550,
        48,
        GOLD
    );

    DrawCenteredText(
        "2027",
        605,
        45,
        YELLOW
    );

    DrawCenteredText(
        "LET THE CELEBRATION BEGIN!",
        655,
        18,
        WHITE
    );

    DrawControls();

    float scale = GetUiScale();

    int helpFont = (int)(15 * scale);

    if (helpFont < 10)
        helpFont = 10;

    DrawText(
        "SPACE/P: PAUSE   R: RESTART   F: FULLSCREEN   M: SOUND",
        12,
        GetScreenHeight() - helpFont - 10,
        helpFont,
        LIGHTGRAY
    );

    DrawFPS(10, 65);
}

// --------------------------------------------------
// INITIALIZATION
// --------------------------------------------------

void Initialize()
{
    SetRandomSeed(2027);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);

    InitWindow(
        WIDTH,
        HEIGHT,
        "Happy New Year 2027 - Interactive Celebration"
    );

    SetTargetFPS(60);

    InitializeCamera();
    InitializeStars();
    InitializeAudio();

    nextLaunch = COUNTDOWN_DURATION;
}

// --------------------------------------------------
// UPDATE AND DRAW
// --------------------------------------------------

void UpdateDrawFrame()
{
    HandleControls();

    float delta = GetFrameTime();

    if (!paused)
    {
        elapsed += delta;

        camera.position.x =
            sinf(elapsed * 0.25f) * 2.0f;

        camera.position.z =
            15.0f + cosf(elapsed * 0.25f);

        camera.target.x =
            sinf(elapsed * 0.25f) * 0.3f;

        UpdateFireworks(delta);
    }

    UpdateAudio();

    BeginDrawing();

    ClearBackground(
        Color{5, 5, 22, 255}
    );

    DrawCelebration();

    if (paused)
    {
        DrawRectangle(
            0,
            0,
            GetScreenWidth(),
            GetScreenHeight(),
            Fade(BLACK, 0.55f)
        );

        DrawCenteredText(
            "PAUSED",
            330,
            55,
            YELLOW
        );

        DrawCenteredText(
            "Press SPACE or P to resume",
            400,
            22,
            WHITE
        );

        DrawControls();
    }

    EndDrawing();
}

// --------------------------------------------------
// SHUTDOWN
// --------------------------------------------------

void ShutdownAudio()
{
    if (!audioDeviceReady)
        return;

    if (rocketSoundReady)
        UnloadSound(rocketSound);

    if (explosionSoundReady)
        UnloadSound(explosionSound);

    if (backgroundMusicReady)
        UnloadMusicStream(backgroundMusic);

    CloseAudioDevice();
}

// --------------------------------------------------
// MAIN
// --------------------------------------------------

int main()
{
    Initialize();

#if defined(PLATFORM_WEB)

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

    ShutdownAudio();
    CloseWindow();

#endif

    return 0;
}
