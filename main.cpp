#define GL_SILENCE_DEPRECATION
#define MINIAUDIO_IMPLEMENTATION

#include "miniaudio.h"
#include <GLFW/glfw3.h>
#include <ImageIO/ImageIO.h>
#include <CoreGraphics/CoreGraphics.h>
#include <CoreFoundation/CoreFoundation.h>
#include <mach-o/dyld.h>

#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>
#include <random>
#include <filesystem>
#include <map>
#include <array>
#include <cstdint>
#include <cctype>

using namespace std;
namespace fs = std::filesystem;

// ========================================
// 1. 기본 설정
// ========================================

const float PI = 3.14159265f;
const float roomWidth = 20.0f;
const float roomDepth = 55.0f;
const float wallHeight = 9.0f;
const float waterHeight = 0.85f;

const float donutDiameter = 1.0f;
const float mannequinHeight = 1.8f;

const float exitX = 20.0f;
const float exitZ = 2.0f;
const float exitWidth = 2.0f;

struct Vec3
{
    float x, y, z;
};

struct Wall
{
    float x, z;
    float width, depth;
};

struct Light
{
    float x, z;
    float intensity;
};

struct Mannequin
{
    float x, z;
    float rotation;
};

struct Model
{
    GLuint displayList = 0;
    GLuint textureID = 0;
};

struct FaceIndex
{
    int vertex = -1;
    int uv = -1;
    int normal = -1;
};

// ========================================
// 2. 플레이어
// ========================================

float playerX = 3.0f;
float playerY = 3.05f;
float playerZ = 2.5f;

float yaw = 180.0f;
float pitch = 0.0f;

float moveSpeed = 3.0f;
float playerRadius = 0.28f;
float mouseSensitivity = 0.12f;

bool firstMouse = true;
bool isMoving = false;
bool inWater();

double lastMouseX = 0;
double lastMouseY = 0;

float cameraBobTime = 0;
float cameraBobAmount = 0;

// ========================================
// 3. 게임 상태
// ========================================

bool chocolateFound = false;
bool gameEnding = false;
bool gameEnded = false;

int chocolateIndex = 0;

float doorProgress = 0;
float endingProgress = 0;

const float doorOpenDuration = 2.0f;
const float doorSlideDistance = 2.1f;
const float endingDuration = 2.0f;

string message;
double messageUntil = 0;

// ========================================
// 4. 물결
// ========================================

struct Ripple
{
    float x, z;
    float age;
};

vector<Ripple> ripples;

const float rippleInterval = 0.45f;
const float rippleLifetime = 3.5f;
const float rippleMaxRadius = 4.0f;
const float rippleOpacity = 0.65f;

const int rippleRingCount = 5;

float rippleTimer = rippleInterval;

// ========================================
// 5. 미로 구조
// ========================================

vector<Wall> walls = {
    {13, 0, 14, 0.5f},
    {10, 55, 20, 0.5f},
    {0, 27.5f, 0.5f, 54.5f},
    {20, 0.5f, 0.5f, 1.0f},
    {20, 29.0f, 0.5f, 52.0f},

    {6.5f, 5, 1, 9.5f},
    {11, 6, 1, 6.5f},
    {15, 6, 5, 1},
    {16, 13, 1, 9},

    {3.125f, 13, 5.75f, 1},
    {8, 18, 1, 10},
    {12, 15, 5, 1},
    {13, 23, 1, 10},

    {17.125f, 21, 5.25f, 1},
    {3.125f, 26, 5.75f, 1},
    {7, 30, 1, 6},
    {16, 31, 1, 6},
    {11, 33, 5, 1},

    {3, 19, 2, 2},
    {12.5f, 11.5f, 2, 2},
    {18, 9, 1.5f, 2},
    {17.5f, 26, 2, 2},
    {3, 32, 2, 2},
    {10, 26, 2, 2}
};

// ========================================
// 6. 천장 조명
// ========================================

vector<Light> lights = {
    {3, 10, 0.85f},
    {9, 3, 0.75f},
    {17, 3, 0.75f},
    {8.5f, 12, 0.65f},
    {3, 16, 0.75f},
    {11, 19, 0.65f},
    {18, 16, 0.75f},
    {5, 22, 0.70f},
    {15.5f, 26, 0.65f},
    {2.5f, 29, 0.75f},
    {10, 30, 0.75f},
    {18.5f, 34, 0.75f},
    {8.0f, 36.0f, 0.90f},
    {12.0f, 36.0f, 0.90f},
    {8.0f, 41.0f, 0.90f},
    {12.0f, 41.0f, 0.90f},
    {8.0f, 46.0f, 0.90f},
    {12.0f, 46.0f, 0.90f},
    {8.0f, 51.0f, 0.90f},
    {12.0f, 51.0f, 0.90f}
};

// ========================================
// 7. 도넛 배치
// ========================================

vector<Vec3> donutPositions = {
    {9, 0, 8},
    {18, 0, 12},
    {5, 0, 24},
    {15.5f, 0, 24},
    {9, 0, 34.5f}
};

// ========================================
// 8. 마네킹 배치
// ========================================

vector<Mannequin> mannequins = {

    {3.0f, 8.0f, 180.0f},
    {15.0f, 13.0f, 90.0f},
    {20.0f, 19.0f, 270.0f},
    {28.5f, 26.0f, 45.0f}
};

// ========================================
// 9. 사운드 시스템
// ========================================

ma_engine audioEngine;

ma_sound ambienceSound;
ma_sound waterDropSound;
ma_sound waterWalkSound;
ma_sound doorOpenSound;
ma_sound pickupSound;
ma_sound lightBuzzSound;

bool audioReady = false;

bool ambienceLoaded = false;
bool waterDropLoaded = false;
bool waterWalkLoaded = false;
bool doorOpenLoaded = false;
bool pickupLoaded = false;
bool lightBuzzLoaded = false;

bool previousChocolateFound = false;

float waterDropTimer = 7.0f;

mt19937 audioRandom(random_device{}());

// ========================================
// 10. 사운드 불러오기
// ========================================

bool loadSound(
    ma_sound& sound,
    const char* path,
    float volume,
    bool loop)
{
    ma_result result = ma_sound_init_from_file(
        &audioEngine,
        path,
        MA_SOUND_FLAG_DECODE |
        MA_SOUND_FLAG_NO_SPATIALIZATION,
        nullptr,
        nullptr,
        &sound
    );

    if (result != MA_SUCCESS)
    {
        cerr << "Sound load error: "
             << path << endl;

        return false;
    }

    ma_sound_set_volume(
        &sound, volume
    );

    ma_sound_set_looping(
        &sound,
        loop ? MA_TRUE : MA_FALSE
    );

    cout << "Sound loaded: "
         << path << endl;

    return true;
}

void initializeAudio()
{
    if (ma_engine_init(
        nullptr,
        &audioEngine
    ) != MA_SUCCESS)
    {
        cerr << "Audio initialization failed."
             << endl;

        return;
    }

    audioReady = true;

    ambienceLoaded = loadSound(
        ambienceSound,
        "sounds/ambience.mp3",
        0.35f,
        true
    );

    waterDropLoaded = loadSound(
        waterDropSound,
        "sounds/water_drop.mp3",
        0.55f,
        false
    );

    waterWalkLoaded = loadSound(
        waterWalkSound,
        "sounds/water_walk.mp3",
        0.65f,
        true
    );

    doorOpenLoaded = loadSound(
        doorOpenSound,
        "sounds/door_open.mp3",
        0.85f,
        false
    );

    pickupLoaded = loadSound(
        pickupSound,
        "sounds/pickup.mp3",
        0.70f,
        false
    );

    lightBuzzLoaded = loadSound(
        lightBuzzSound,
        "sounds/light_buzz.mp3",
        0.25f,
        true
    );

    if (ambienceLoaded)
        ma_sound_start(&ambienceSound);

    if (lightBuzzLoaded)
    {
        ma_sound_set_volume(
            &lightBuzzSound, 0.0f
        );

        ma_sound_start(&lightBuzzSound);
    }
}

void playSoundOnce(ma_sound& sound)
{
    ma_sound_stop(&sound);

    ma_sound_seek_to_pcm_frame(
        &sound, 0
    );

    ma_sound_start(&sound);
}

// ========================================
// 11. 사운드 업데이트
// ========================================

void updateAudio(float dt)
{
    if (!audioReady)
        return;

    // 엔딩에서 모든 사운드 페이드아웃

    if (gameEnding || gameEnded)
    {
        if (waterWalkLoaded)
            ma_sound_stop(&waterWalkSound);

        float volume = gameEnded ?
            0.0f :
            1.0f - endingProgress;

        ma_engine_set_volume(
            &audioEngine,
            clamp(volume, 0.0f, 1.0f)
        );

        if (gameEnded)
        {
            if (ambienceLoaded)
                ma_sound_stop(&ambienceSound);

            if (lightBuzzLoaded)
                ma_sound_stop(&lightBuzzSound);

            if (waterDropLoaded)
                ma_sound_stop(&waterDropSound);

            if (doorOpenLoaded)
                ma_sound_stop(&doorOpenSound);

            if (pickupLoaded)
                ma_sound_stop(&pickupSound);
        }

        return;
    }

    // 물속 발걸음

    if (waterWalkLoaded)
    {
        if (isMoving && inWater())
        {
            if (!ma_sound_is_playing(
                &waterWalkSound))
            {
                ma_sound_start(
                    &waterWalkSound
                );
            }
        }
        else
        {
            if (ma_sound_is_playing(
                &waterWalkSound))
            {
                ma_sound_stop(
                    &waterWalkSound
                );

                ma_sound_seek_to_pcm_frame(
                    &waterWalkSound, 0
                );
            }
        }
    }

    // 무작위 물방울 소리

    waterDropTimer -= dt;

    if (waterDropTimer <= 0.0f)
    {
        if (waterDropLoaded)
            playSoundOnce(waterDropSound);

        uniform_real_distribution<float>
            interval(5.0f, 15.0f);

        waterDropTimer =
            interval(audioRandom);
    }

    // 조명과의 거리에 따른 전기 소리

    if (lightBuzzLoaded)
    {
        float nearestDistance = 100.0f;

        for (const Light& light : lights)
        {
            float dx = playerX - light.x;
            float dy = playerY - (wallHeight - 0.1f);
            float dz = playerZ - light.z;

            float distance = sqrt(
                dx * dx +
                dy * dy +
                dz * dz
            );

            nearestDistance = min(
                nearestDistance,
                distance
            );
        }

        float volume = clamp(
            1.0f - nearestDistance / 6.0f,
            0.0f,
            1.0f
        );

        ma_sound_set_volume(
            &lightBuzzSound,
            volume * 0.25f
        );
    }

    // 초코 도넛 획득 및 철문 소리

    if (chocolateFound &&
        !previousChocolateFound)
    {
        if (pickupLoaded)
            playSoundOnce(pickupSound);

        if (doorOpenLoaded)
            playSoundOnce(doorOpenSound);
    }

    previousChocolateFound =
        chocolateFound;
}

// ========================================
// 12. 사운드 자원 정리
// ========================================

void shutdownAudio()
{
    if (!audioReady)
        return;

    if (ambienceLoaded)
        ma_sound_uninit(&ambienceSound);

    if (waterDropLoaded)
        ma_sound_uninit(&waterDropSound);

    if (waterWalkLoaded)
        ma_sound_uninit(&waterWalkSound);

    if (doorOpenLoaded)
        ma_sound_uninit(&doorOpenSound);

    if (pickupLoaded)
        ma_sound_uninit(&pickupSound);

    if (lightBuzzLoaded)
        ma_sound_uninit(&lightBuzzSound);

    ma_engine_uninit(&audioEngine);

    audioReady = false;
}

// ========================================
// 13. 실행 파일 경로
// ========================================

void setExecutableDirectory()
{
    uint32_t size = 0;

    _NSGetExecutablePath(nullptr, &size);

    if (size == 0)
        return;

    vector<char> path(size);

    if (_NSGetExecutablePath(
        path.data(), &size
    ) == 0)
    {
        error_code ec;

        fs::path executable =
            fs::canonical(path.data(), ec);

        if (!ec)
        {
            fs::path folder =
                executable.parent_path();

            if (fs::exists(folder / "models"))
            {
                fs::current_path(folder, ec);
            }
            else if (fs::exists(
                folder / "../Resources/models"))
            {
                fs::current_path(
                    folder / "../Resources", ec
                );
            }
        }
    }

    cout << "Working directory: "
         << fs::current_path() << endl;
}

// ========================================
// 14. 기본 계산
// ========================================

float smoothStep(float t)
{
    t = clamp(t, 0.0f, 1.0f);

    return t * t * (3.0f - 2.0f * t);
}

Vec3 subtract(Vec3 a, Vec3 b)
{
    return {
        a.x - b.x,
        a.y - b.y,
        a.z - b.z
    };
}

Vec3 crossProduct(Vec3 a, Vec3 b)
{
    return {
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

Vec3 normalize(Vec3 v)
{
    float length = sqrt(
        v.x * v.x +
        v.y * v.y +
        v.z * v.z
    );

    if (length < 0.000001f)
        return {0, 1, 0};

    return {
        v.x / length,
        v.y / length,
        v.z / length
    };
}

// ========================================
// 15. 조명 밝기
// ========================================



float globalPower(double time);
float getLightIntensity(int index, double time);


float getBrightness(float x, float y, float z)
{
    float brightness = 0.085f;

    for (const Light& light : lights)
    {
        float dx = x - light.x;
        float dy = y - (wallHeight - 0.1f);
        float dz = z - light.z;

        float distanceSquared =
            dx * dx + dy * dy + dz * dz;

        brightness +=
            light.intensity * 0.85f /
            (1.0f + distanceSquared * 0.10f);
    }

    float poolBlend = smoothStep(
        clamp(
            (z - 32.0f) / 5.0f,
            0.0f, 1.0f
        )
    );

    float centerDistance =
        abs(x - roomWidth * 0.5f);

    float centerLight = exp(
        -(centerDistance * centerDistance)
        / 38.0f
    );

    float sideShade =
        0.30f + 0.70f * centerLight;

    brightness *=
        1.0f - poolBlend * (1.0f - sideShade);

    return clamp(
        brightness, 0.045f, 0.78f
    );
}




// ========================================
// 16. 기본 정점
// ========================================

void drawVertex(
    Vec3 p,
    Vec3 color,
    bool lit = true,
    float alpha = 1.0f)
{
    float b = lit ?
        getBrightness(p.x, p.y, p.z) :
        1.0f;

    glColor4f(
        color.x * b,
        color.y * b,
        color.z * b,
        alpha
    );

    glVertex3f(p.x, p.y, p.z);
}

void drawQuad(
    Vec3 a, Vec3 b,
    Vec3 c, Vec3 d,
    Vec3 color,
    bool lit = true,
    float alpha = 1.0f)
{
    drawVertex(a, color, lit, alpha);
    drawVertex(b, color, lit, alpha);
    drawVertex(c, color, lit, alpha);
    drawVertex(d, color, lit, alpha);
}

// ========================================
// 17. 직육면체
// ========================================

void drawBox(
    float x, float y, float z,
    float w, float h, float d,
    Vec3 color)
{
    float l = x - w / 2;
    float r = x + w / 2;

    float b = y - h / 2;
    float t = y + h / 2;

    float f = z - d / 2;
    float k = z + d / 2;

    glBegin(GL_QUADS);

    drawQuad(
        {l,b,f}, {r,b,f},
        {r,t,f}, {l,t,f},
        color, false
    );

    drawQuad(
        {l,b,k}, {r,b,k},
        {r,t,k}, {l,t,k},
        color, false
    );

    drawQuad(
        {l,b,f}, {l,b,k},
        {l,t,k}, {l,t,f},
        color, false
    );

    drawQuad(
        {r,b,f}, {r,b,k},
        {r,t,k}, {r,t,f},
        color, false
    );

    drawQuad(
        {l,t,f}, {r,t,f},
        {r,t,k}, {l,t,k},
        color, false
    );

    drawQuad(
        {l,b,f}, {r,b,f},
        {r,b,k}, {l,b,k},
        color, false
    );

    glEnd();
}

// ========================================
// 18. 타일 벽
// ========================================

void drawTiledWall(const Wall& wall)
{
    drawBox(
        wall.x,
        wallHeight / 2,
        wall.z,
        wall.width,
        wallHeight,
        wall.depth,
        {0.065f, 0.085f, 0.10f}
    );

    float left =
        wall.x - wall.width / 2;

    float right =
        wall.x + wall.width / 2;

    float front =
        wall.z - wall.depth / 2;

    float back =
        wall.z + wall.depth / 2;

    const float tileSize = 0.25f;
    const float gap = 0.006f;

    glBegin(GL_QUADS);

    for (int side = 0; side < 4; side++)
    {
        bool alongX = side < 2;

        float start =
            alongX ? left : front;

        float end =
            alongX ? right : back;

        for (float u = start;
             u < end - 0.012f;
             u += tileSize)
        {
            for (float y = 0;
                 y < wallHeight - 0.012f;
                 y += tileSize)
            {
                float a = u + gap;

                float b =
                    min(u + tileSize, end)
                    - gap;

                float low = y + gap;

                float high =
                    min(y + tileSize, wallHeight)
                    - gap;

                float noise = sin(
                    u * 17.3f +
                    y * 29.7f +
                    wall.x * 8.3f +
                    wall.z * 13.1f +
                    side * 7.1f
                );

                float variation =
                    0.94f + noise * 0.06f;

                float stain = max(
                    0.0f,
                    sin(u * 1.7f + wall.x * 0.7f) *
                    cos(y * 3.2f + wall.z * 0.8f)
                );

                float stainHeight =
                    waterHeight + 0.12f +
                    0.08f *
                    sin(u * 2.3f + wall.z);

                float waterStain = exp(
                    -pow(
                        (y - stainHeight) / 0.30f,
                        2.0f
                    )
                );

                float dirt =
                    1.0f -
                    stain * 0.13f -
                    waterStain * 0.20f;

                Vec3 color = {
                    0.58f * variation * dirt,
                    0.66f * variation * dirt,
                    0.73f * variation * dirt
                };

                if (alongX)
                {
                    float z = side == 0 ?
                        front - 0.002f :
                        back + 0.002f;

                    drawQuad(
                        {a,low,z},
                        {b,low,z},
                        {b,high,z},
                        {a,high,z},
                        color
                    );
                }
                else
                {
                    float x = side == 2 ?
                        left - 0.002f :
                        right + 0.002f;

                    drawQuad(
                        {x,low,a},
                        {x,low,b},
                        {x,high,b},
                        {x,high,a},
                        color
                    );
                }
            }
        }
    }

    glEnd();
}

// ========================================
// 19. 바닥 및 천장
// ========================================

float floorHeight(float x, float z)
{
    if (x >= 0 && x <= 6.0f)
    {
        if (z >= 0 && z < 4.0f)
            return 1.4f;

        if (z >= 4.0f && z < 7.5f)
        {
            int step = int((z - 4.0f) / 0.35f);
            return max(0.0f, 1.4f - 0.14f * (step + 1));
        }
    }

    return 0.0f;
}

bool inWater()
{
    return floorHeight(playerX, playerZ) < waterHeight;
}

void drawPlane(
    float y,
    Vec3 color,
    float gap,
    float alpha = 1.0f,
    bool aged = false)
{
    const float step = 0.5f;

    glBegin(GL_QUADS);

    for (float x = 0;
         x < roomWidth;
         x += step)
    {
        for (float z = 0;
             z < roomDepth;
             z += step)
        {
            if (y == waterHeight &&
        floorHeight(x + 0.25f, z + 0.25f) >= waterHeight)
        continue;

    Vec3 tileColor = color;

            if (aged)
            {
                float noise =
                    sin(x * 13.7f + z * 19.3f);

                float stain = max(
                    0.0f,
                    sin(x * 0.8f) *
                    cos(z * 1.1f)
                );

                float variation =
                    0.94f +
                    noise * 0.06f -
                    stain * 0.10f;

                tileColor.x *= variation;
                tileColor.y *= variation;
                tileColor.z *= variation;
            }

            drawQuad(
                {x+gap, y, z+gap},
                {x+step-gap, y, z+gap},
                {x+step-gap, y, z+step-gap},
                {x+gap, y, z+step-gap},
                tileColor,
                true,
                alpha
            );
        }
    }

    glEnd();
}


void drawRoom()
{
    drawBox(
        10, -0.1f, 27.5f,
        20, 0.2f, 55,
        {0.055f, 0.075f, 0.09f}
    );

    drawPlane(
        0.002f,
        {0.26f, 0.34f, 0.40f},
        0.008f, 1.0f, true
    );

    drawPlane(
        wallHeight,
        {0.22f, 0.26f, 0.31f},
        0, 1.0f, true
    );

    for (const Wall& wall : walls)
        drawTiledWall(wall);

    // 건조한 시작 공간
    drawBox(
        3, 0.7f, 2,
        6, 1.4f, 4,
        {0.62f, 0.64f, 0.59f}
    );

    // 계단 10개
    for (int i = 0; i < 10; ++i)
    {
        float h = 1.4f - 0.14f * (i + 1);

        if (h > 0.001f)
        {
            drawBox(
                3, h / 2,
                4.0f + (i + 0.5f) * 0.35f,
                6, h, 0.35f,
                {0.62f, 0.64f, 0.59f}
            );
        }
    }

    
// 사진 참고: 원형 터널 + 개방형 미끄럼틀


    
    Vec3 slideColors[8] = {
        {0.20f, 0.27f, 0.10f},
        {0.08f, 0.58f, 0.29f},
        {0.48f, 0.72f, 0.24f},
        {0.24f, 0.66f, 0.73f},
        {0.32f, 0.29f, 0.66f},
        {0.10f, 0.48f, 0.45f},
        {0.64f, 0.65f, 0.23f},
        {0.18f, 0.48f, 0.65f}
    };

    const float outerRadius = 1.1475f;
    const float radius = outerRadius - 0.08f;

    const float spacing = 2.315f;

    const int longitudinal = 100;
    const int radial = 64;

    for (int k = 0; k < 8; ++k)
    {
        float cx =
            roomWidth * 0.5f
            + (k - 3.5f) * spacing;

        Vec3 color = slideColors[k];

        // 수영장 방향에서 뒤쪽 방향으로 생성
        // 하단 Z = 44m, 상단 Z = 53m

        auto centerY = [&](float t)
        {
            // 양 끝에서 완만하게 연결
            float u = clamp(
                (t - 0.12f) / 0.76f,
                0.0f, 1.0f
            );

            return waterHeight + radius
                + (7.4f - waterHeight - radius)
                * smoothStep(u);
        };

        auto centerZ = [&](float t)
        {
            return roomDepth - 14.0f + 12.0f * t;
        };

        // 하단은 반원, 상단은 완전한 원형
        auto openingAngle = [&](float t)
        {
            float u = smoothStep(
                clamp(
                    (t - 0.60f) / 0.25f,
                    0.0f, 1.0f
                )
            );

            return PI * (0.5f + 0.5f * u);
        };

        auto point = [&](float t, float q, float r)
        {
            float a = q * openingAngle(t);

            float u = clamp(
                (t - 0.12f) / 0.76f,
                0.0f, 1.0f
            );

            float dy =
                (7.4f - waterHeight - radius)
                * 6.0f * u * (1.0f - u)
                / 0.76f;

            float dz = 12.0f;

            float length = sqrt(dy * dy + dz * dz);

            return Vec3{
                cx + r * sin(a),

                centerY(t)
                    - r * cos(a) * dz / length,

                centerZ(t)
                    + r * cos(a) * dy / length
            };
        };

        auto vertex = [&](float t, float q,
                          float r, bool inner)
        {
            Vec3 v = point(t, q, r);

            float brightness = getBrightness(
                v.x, v.y, v.z
            );

            float a = q * openingAngle(t);

            float shade =
                0.48f + 0.52f * abs(sin(a));

            
            // LONG_GLOSSY_SLIDES_V2

            // 중앙 조명에 따른 반사 강도
            float centerDistance =
                abs(v.x - roomWidth * 0.5f);

            float lightFactor =
                0.18f + 0.82f * exp(
                    -(centerDistance * centerDistance)
                    / 38.0f
                );

            // 길게 이어지는 강한 하이라이트
            float narrowHighlight =
                0.70f * pow(
                    max(0.0f, cos(a - 0.55f)),
                    90.0f
                );

            // 부드럽게 퍼지는 반사광
            float softHighlight =
                0.20f * pow(
                    max(0.0f, cos(a - 0.55f)),
                    14.0f
                );

            // 반대편의 약한 반사광
            float secondHighlight =
                0.22f * pow(
                    max(0.0f, cos(a + 0.65f)),
                    65.0f
                );

            float gloss =
                (
                    narrowHighlight
                    + softHighlight
                    + secondHighlight
                )
                * lightFactor
                * (0.55f + 0.45f * brightness);


            float dark =
                inner
                ? 1.0f - 0.72f * smoothStep(
                    clamp(
                        (t - 0.85f) / 0.15f,
                        0.0f, 1.0f
                    )
                )
                : 1.0f;

            glColor3f(
                clamp(
                    (color.x * brightness * shade
                    + gloss) * dark, 0.0f, 1.0f
                ),
                clamp(
                    (color.y * brightness * shade
                    + gloss) * dark, 0.0f, 1.0f
                ),
                clamp(
                    (color.z * brightness * shade
                    + gloss) * dark, 0.0f, 1.0f
                )
            );

            glVertex3f(v.x, v.y, v.z);
        };

        glBegin(GL_QUADS);

        for (int i = 0; i < longitudinal; ++i)
        {
            float t0 = float(i) / longitudinal;
            float t1 = float(i + 1) / longitudinal;

            for (int j = 0; j < radial; ++j)
            {
                float q0 = -1.0f
                    + 2.0f * j / radial;

                float q1 = -1.0f
                    + 2.0f * (j + 1) / radial;

                // 내부 표면
                vertex(t0, q0, radius, true);
                vertex(t1, q0, radius, true);
                vertex(t1, q1, radius, true);
                vertex(t0, q1, radius, true);

                // 외부 표면
                vertex(t0, q0, outerRadius, false);
                vertex(t0, q1, outerRadius, false);
                vertex(t1, q1, outerRadius, false);
                vertex(t1, q0, outerRadius, false);
            }

            // 양쪽 가장자리 마감
            for (float q : {-1.0f, 1.0f})
            {
                vertex(t0, q, radius, false);
                vertex(t1, q, radius, false);
                vertex(t1, q, outerRadius, false);
                vertex(t0, q, outerRadius, false);
            }
        }

        // 상단 및 하단 테두리
        for (float t : {0.0f, 1.0f})
        {
            for (int j = 0; j < radial; ++j)
            {
                float q0 = -1.0f
                    + 2.0f * j / radial;

                float q1 = -1.0f
                    + 2.0f * (j + 1) / radial;

                vertex(t, q0, radius, false);
                vertex(t, q1, radius, false);
                vertex(t, q1, outerRadius, false);
                vertex(t, q0, outerRadius, false);
            }
        }

        glEnd();

        // 상단 터널 깊숙한 곳의 어두운 내부
        glColor3f(0.008f, 0.015f, 0.018f);

        glBegin(GL_TRIANGLE_FAN);

        glVertex3f(cx, centerY(1.0f), centerZ(1.0f));

        for (int j = 0; j <= radial; ++j)
        {
            float q = -1.0f + 2.0f * j / radial;

            Vec3 v = point(1.0f, q, radius);

            glVertex3f(v.x, v.y, v.z);
        }

        glEnd();
    }



}


// ========================================
// 20. 조명 깜빡임
// ========================================




// GLOBAL_BLACKOUT_V3



float globalPower(double time)
{
    const double period = 26.0;

    double cycle = floor(time / period);
    double t = fmod(time, period);

    const double blackoutStart = 18.0;
    const double blackoutEnd = 20.2;

    // 정전 직전 불안정한 밝기
    if (t >= 16.5 && t < 17.6)
    {
        float u = float((t - 16.5) / 1.1);

        return 1.0f -
            0.35f * pow(sin(u * PI), 2.0f);
    }

    // 비교적 빠르게 소등
    if (t >= 17.6 && t < 18.0)
    {
        float u = float((t - 17.6) / 0.4);

        return 1.0f - smoothStep(u);
    }

    // 2.2초 동안 전체 소등
    if (t >= blackoutStart &&
        t < blackoutEnd)
    {
        return 0.0f;
    }

    // 불안정한 재점등
    double recoveryDuration =
        1.25 + 0.25 * sin(cycle * 2.37);

    if (t >= blackoutEnd &&
        t < blackoutEnd + recoveryDuration)
    {
        float u = float(
            (t - blackoutEnd) /
            recoveryDuration
        );

        float recovery = smoothStep(u);

        float flicker =
            0.22f *
            sin(u * PI * 3.0f) *
            sin(u * PI);

        return clamp(
            recovery + flicker,
            0.0f, 1.0f
        );
    }

    return 1.0f;
}






float getLightIntensity(int index, double time)
{
    
    float power = globalPower(time);

    // SEVEN_SECOND_FLICKER
    // 조명마다 조금씩 다른 시점에 깜박임
    double flickerPhase = fmod(
        time + (index % 4) * 0.18,
        7.0
    );

    if (flickerPhase < 0.6)
    {
        float u = float(flickerPhase / 0.6);

        double cycle = floor(time / 7.0);

        float strength =
            0.425f + 0.125f *
            sin(cycle * 2.17 + index);

        float flicker =
            1.0f - strength *
            pow(sin(u * PI), 2.0f);

        power *= flicker;
    }


    if (power <= 0.0f)
        return 0.0f;

    float intensity = lights[index].intensity;

    // 일부 조명은 정상 작동
    if (index % 4 == 0)
        return intensity * power;

    const double period = 20.0;

    double phase = fmod(
        time + index * 3.731,
        period
    );

    double cycle = floor(
        (time + index * 3.731) / period
    );

    float localPower = 1.0f;

    // 정상 점등
    if (phase < 10.0)
    {
        localPower = 1.0f;
    }

    // 첫 번째 불안정한 밝기 변화
    else if (phase < 11.2)
    {
        float u = float(
            (phase - 10.0) / 1.2
        );

        localPower =
            1.0f - 0.55f *
            pow(sin(u * PI), 2.0f);
    }

    // 잠시 정상 점등
    else if (phase < 12.0)
    {
        localPower = 1.0f;
    }

    // 두 번째 밝기 변화
    else if (phase < 13.0)
    {
        float u = float(phase - 12.0);

        localPower =
            1.0f - 0.35f *
            pow(sin(u * PI), 2.0f);
    }

    // 소등
    else if (phase < 13.4)
    {
        float u = float(
            (phase - 13.0) / 0.4
        );

        localPower =
            1.0f - smoothStep(u);
    }

    // 완전히 꺼진 상태 유지
    else if (phase < 16.4)
    {
        localPower = 0.0f;
    }

    // 불안정한 재점등
    else
    {
        double recoveryDuration =
            1.25 + 0.25 *
            sin(index * 2.17 + cycle);

        float u = clamp(
            float(
                (phase - 16.4) /
                recoveryDuration
            ),
            0.0f, 1.0f
        );

        float recovery = smoothStep(u);

        float flicker =
            0.25f *
            sin(u * PI * 3.0f) *
            sin(u * PI);

        localPower = clamp(
            recovery + flicker,
            0.0f, 1.0f
        );
    }

    return intensity * localPower * power;
}






void drawCeilingLights(double time)
{
    for (int i = 0;
         i < int(lights.size());
         i++)
    {
        const Light& light = lights[i];

        float intensity =
            getLightIntensity(i, time);

        drawBox(
            light.x, wallHeight - 0.05f, light.z,
            1.25f, 0.08f, 1.25f,
            {0.10f, 0.13f, 0.16f}
        );

        drawBox(
            light.x, wallHeight - 0.10f, light.z,
            1.10f, 0.04f, 1.10f,
            {
                0.68f * intensity,
                0.83f * intensity,
                0.98f * intensity
            }
        );
    }
}

// ========================================
// 21. 수면
// ========================================

void drawWater()
{
    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);

    drawPlane(
        waterHeight,
        {0.055f, 0.15f, 0.22f},
        0,
        0.72f
    );

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

void drawAmbientWater(double time)
{
    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);
    glDisable(GL_TEXTURE_2D);

    const float step = 0.5f;

    auto vertex = [&](float x, float z)
    {
        float wave1 = sin(
            x * 2.1f +
            z * 1.4f +
            time * 0.8f
        );

        float wave2 = sin(
            x * 1.2f -
            z * 2.3f -
            time * 0.6f
        );

        float wave =
            wave1 * 0.5f +
            wave2 * 0.5f;

        float alpha =
            0.015f +
            (wave + 1.0f) * 0.025f;

        glColor4f(
            0.35f, 0.58f, 0.68f, alpha
        );

        glVertex3f(
            x,
            waterHeight + 0.004f,
            z
        );
    };

    glBegin(GL_QUADS);

    for (float x = 0;
         x < roomWidth;
         x += step)
    {
        for (float z = 0;
             z < roomDepth;
             z += step)
        {
            vertex(x, z);
            vertex(x + step, z);
            vertex(x + step, z + step);
            vertex(x, z + step);
        }
    }

    glEnd();

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// ========================================
// 22. 철문 위치
// ========================================

float getDoorZ()
{
    return exitZ +
        smoothStep(doorProgress) *
        doorSlideDistance;
}

Wall getExitDoor()
{
    return {
        exitX - 0.70f,
        getDoorZ(),
        0.15f,
        1.8f
    };
}

bool isDoorOpen()
{
    return chocolateFound &&
           doorProgress >= 1.0f;
}

// ========================================
// 23. 선분 충돌 검사
// ========================================

bool segmentHitsWall(
    float startX,
    float startZ,
    float endX,
    float endZ,
    const Wall& wall)
{
    float minX =
        wall.x - wall.width / 2;

    float maxX =
        wall.x + wall.width / 2;

    float minZ =
        wall.z - wall.depth / 2;

    float maxZ =
        wall.z + wall.depth / 2;

    float dx = endX - startX;
    float dz = endZ - startZ;

    float tMin = 0;
    float tMax = 1;

    auto checkAxis = [&](
        float origin,
        float direction,
        float minimum,
        float maximum)
    {
        if (abs(direction) < 0.000001f)
        {
            return origin >= minimum &&
                   origin <= maximum;
        }

        float t1 =
            (minimum - origin) / direction;

        float t2 =
            (maximum - origin) / direction;

        if (t1 > t2)
            swap(t1, t2);

        tMin = max(tMin, t1);
        tMax = min(tMax, t2);

        return tMin <= tMax;
    };

    if (!checkAxis(
        startX, dx, minX, maxX))
        return false;

    if (!checkAxis(
        startZ, dz, minZ, maxZ))
        return false;

    return true;
}

bool ripplePathClear(
    float startX,
    float startZ,
    float endX,
    float endZ)
{
    if (endX < 0 ||
        endX > roomWidth ||
        endZ < 0 ||
        endZ > roomDepth)
    {
        return false;
    }

    for (const Wall& wall : walls)
    {
        if (segmentHitsWall(
            startX, startZ,
            endX, endZ,
            wall))
        {
            return false;
        }
    }

    if (!isDoorOpen())
    {
        if (segmentHitsWall(
            startX, startZ,
            endX, endZ,
            getExitDoor()))
        {
            return false;
        }
    }

    return true;
}

// ========================================
// 24. 물결 업데이트
// ========================================

void updateRipples(float dt)
{
    for (Ripple& ripple : ripples)
        ripple.age += dt;

    ripples.erase(
        remove_if(
            ripples.begin(),
            ripples.end(),
            [](const Ripple& ripple)
            {
                return ripple.age >=
                    rippleLifetime;
            }
        ),
        ripples.end()
    );

    if (isMoving && inWater() &&
        !gameEnding &&
        !gameEnded)
    {
        rippleTimer += dt;

        if (rippleTimer >= rippleInterval)
        {
            ripples.push_back({
                playerX,
                playerZ,
                0.0f
            });

            rippleTimer = 0;
        }
    }
    else
    {
        rippleTimer = rippleInterval;
    }
}

// ========================================
// 25. 물결 렌더링
// ========================================

void drawRipples()
{
    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glDepthMask(GL_FALSE);
    glDisable(GL_TEXTURE_2D);

    const int segments = 128;

    for (const Ripple& ripple : ripples)
    {
        float progress = clamp(
            ripple.age / rippleLifetime,
            0.0f, 1.0f
        );

        float expansion =
            1.0f -
            pow(1.0f - progress, 1.6f);

        float radius =
            0.30f +
            expansion *
            (rippleMaxRadius - 0.30f);

        float fade = pow(
            max(0.0f, 1.0f - progress),
            0.8f
        );

        for (int ring = 0;
             ring < rippleRingCount;
             ring++)
        {
            float ringRadius =
                radius - ring * 0.23f;

            if (ringRadius <= 0.06f)
                continue;

            float alpha =
                rippleOpacity *
                fade *
                (1.0f - ring * 0.13f);

            float thickness =
                0.065f +
                ringRadius * 0.012f;

            glBegin(GL_QUADS);

            for (int i = 0;
                 i < segments;
                 i++)
            {
                float a1 =
                    2.0f * PI * i / segments;

                float a2 =
                    2.0f * PI *
                    (i + 1) / segments;

                float r1 =
                    ringRadius +
                    0.035f *
                    sin(a1 * 7 + ripple.age * 3) +
                    0.018f *
                    sin(a1 * 13 - ripple.age * 2);

                float r2 =
                    ringRadius +
                    0.035f *
                    sin(a2 * 7 + ripple.age * 3) +
                    0.018f *
                    sin(a2 * 13 - ripple.age * 2);

                float inner1 =
                    max(0.01f, r1 - thickness);

                float inner2 =
                    max(0.01f, r2 - thickness);

                float outer1 =
                    r1 + thickness;

                float outer2 =
                    r2 + thickness;

                float ox1 =
                    ripple.x + outer1 * cos(a1);

                float oz1 =
                    ripple.z + outer1 * sin(a1);

                float ox2 =
                    ripple.x + outer2 * cos(a2);

                float oz2 =
                    ripple.z + outer2 * sin(a2);

                if (!ripplePathClear(
                    ripple.x, ripple.z, ox1, oz1) ||
                    !ripplePathClear(
                    ripple.x, ripple.z, ox2, oz2))
                {
                    continue;
                }

                auto vertex = [&](
                    float r,
                    float angle,
                    float opacity)
                {
                    glColor4f(
                        0.48f,
                        0.68f,
                        0.80f,
                        opacity
                    );

                    glVertex3f(
                        ripple.x + r * cos(angle),
                        waterHeight + 0.012f,
                        ripple.z + r * sin(angle)
                    );
                };

                vertex(inner1, a1, 0);
                vertex(inner2, a2, 0);
                vertex(r2, a2, alpha);
                vertex(r1, a1, alpha);

                vertex(r1, a1, alpha);
                vertex(r2, a2, alpha);
                vertex(outer2, a2, 0);
                vertex(outer1, a1, 0);
            }

            glEnd();
        }
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// ========================================
// 26. 철문 애니메이션
// ========================================

void updateDoor(float dt)
{
    if (chocolateFound)
    {
        doorProgress +=
            dt / doorOpenDuration;

        doorProgress = clamp(
            doorProgress,
            0.0f,
            1.0f
        );
    }
}

void drawExit()
{
    drawBox(
        exitX, 2.9f, exitZ,
        0.5f, 0.6f, exitWidth,
        {0.16f, 0.19f, 0.22f}
    );

    drawBox(
        exitX - 0.42f,
        1.3f,
        exitZ - 0.95f,
        0.3f, 2.6f, 0.1f,
        {0.17f, 0.20f, 0.23f}
    );

    drawBox(
        exitX - 0.42f,
        1.3f,
        exitZ + 0.95f,
        0.3f, 2.6f, 0.1f,
        {0.17f, 0.20f, 0.23f}
    );

    drawBox(
        exitX - 0.70f,
        2.65f,
        exitZ + 1.0f,
        0.22f, 0.09f, 4.0f,
        {0.12f, 0.15f, 0.18f}
    );

    float doorZ = getDoorZ();

    drawBox(
        exitX - 0.70f,
        1.3f,
        doorZ,
        0.15f, 2.6f, 1.8f,
        {0.055f, 0.070f, 0.085f}
    );

    for (int i = 0; i < 3; i++)
    {
        drawBox(
            exitX - 0.785f,
            0.5f + i * 0.75f,
            doorZ,
            0.025f, 0.025f, 1.65f,
            {0.15f, 0.18f, 0.20f}
        );
    }

    drawBox(
        exitX - 0.85f,
        1.15f,
        doorZ + 0.6f,
        0.15f, 0.10f, 0.20f,
        {0.35f, 0.40f, 0.43f}
    );

    drawBox(
        exitX - 0.43f,
        2.95f,
        exitZ,
        0.15f, 0.32f, 1.6f,
        {0.045f, 0.055f, 0.065f}
    );

    Vec3 exitColor = chocolateFound ?
        Vec3{0.10f, 0.90f, 0.35f} :
        Vec3{0.85f, 0.055f, 0.045f};

    drawBox(
        exitX - 0.53f,
        2.95f,
        exitZ,
        0.08f, 0.23f, 1.45f,
        exitColor
    );
}

// ========================================
// 27. PNG 텍스처 불러오기
// ========================================

GLuint loadTexture(const string& path)
{
    CFURLRef url =
        CFURLCreateFromFileSystemRepresentation(
            nullptr,
            reinterpret_cast<const UInt8*>(
                path.data()
            ),
            path.size(),
            false
        );

    if (!url)
        return 0;

    CGImageSourceRef source =
        CGImageSourceCreateWithURL(
            url, nullptr
        );

    CFRelease(url);

    if (!source)
    {
        cerr << "Texture error: "
             << path << endl;

        return 0;
    }

    CGImageRef image =
        CGImageSourceCreateImageAtIndex(
            source, 0, nullptr
        );

    CFRelease(source);

    if (!image)
        return 0;

    size_t width =
        CGImageGetWidth(image);

    size_t height =
        CGImageGetHeight(image);

    vector<unsigned char> pixels(
        width * height * 4
    );

    CGColorSpaceRef colorSpace =
        CGColorSpaceCreateDeviceRGB();

    CGContextRef context =
        CGBitmapContextCreate(
            pixels.data(),
            width,
            height,
            8,
            width * 4,
            colorSpace,
            kCGImageAlphaPremultipliedLast |
            kCGBitmapByteOrder32Big
        );

    CGColorSpaceRelease(colorSpace);

    if (!context)
    {
        CGImageRelease(image);
        return 0;
    }

    CGContextDrawImage(
        context,
        CGRectMake(0, 0, width, height),
        image
    );

    CGContextRelease(context);
    CGImageRelease(image);

    for (size_t y = 0;
         y < height / 2;
         y++)
    {
        for (size_t x = 0;
             x < width * 4;
             x++)
        {
            swap(
                pixels[y * width * 4 + x],
                pixels[
                    (height - 1 - y) *
                    width * 4 + x
                ]
            );
        }
    }

    GLuint textureID = 0;

    glGenTextures(1, &textureID);

    glBindTexture(
        GL_TEXTURE_2D,
        textureID
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MIN_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_MAG_FILTER,
        GL_LINEAR
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_S,
        GL_REPEAT
    );

    glTexParameteri(
        GL_TEXTURE_2D,
        GL_TEXTURE_WRAP_T,
        GL_REPEAT
    );

    glTexImage2D(
        GL_TEXTURE_2D,
        0,
        GL_RGBA,
        static_cast<GLsizei>(width),
        static_cast<GLsizei>(height),
        0,
        GL_RGBA,
        GL_UNSIGNED_BYTE,
        pixels.data()
    );

    return textureID;
}

// ========================================
// 28. OBJ 인덱스 처리
// ========================================

int parseIndex(
    const string& text,
    int count)
{
    if (text.empty())
        return -1;

    try
    {
        int index = stoi(text);

        if (index > 0)
            return index - 1;

        if (index < 0)
            return count + index;
    }
    catch (...)
    {
        return -1;
    }

    return -1;
}

FaceIndex parseFace(
    const string& token,
    int vertexCount,
    int uvCount,
    int normalCount)
{
    FaceIndex result;

    size_t first =
        token.find('/');

    if (first == string::npos)
    {
        result.vertex =
            parseIndex(token, vertexCount);

        return result;
    }

    result.vertex = parseIndex(
        token.substr(0, first),
        vertexCount
    );

    size_t second =
        token.find('/', first + 1);

    if (second == string::npos)
    {
        result.uv = parseIndex(
            token.substr(first + 1),
            uvCount
        );
    }
    else
    {
        result.uv = parseIndex(
            token.substr(
                first + 1,
                second - first - 1
            ),
            uvCount
        );

        result.normal = parseIndex(
            token.substr(second + 1),
            normalCount
        );
    }

    return result;
}

// ========================================
// 29. OBJ 모델 불러오기
// ========================================

Model loadModel(
    const string& folder,
    bool mannequin = false)
{
    Model model;

    fs::path objPath =
        fs::path(folder) / "model.obj";

    if (!fs::exists(objPath))
    {
        if (fs::is_directory(folder))
        {
            for (const auto& entry :
                 fs::directory_iterator(folder))
            {
                string extension =
                    entry.path().extension().string();

                transform(
                    extension.begin(),
                    extension.end(),
                    extension.begin(),
                    [](unsigned char c)
                    {
                        return char(tolower(c));
                    }
                );

                if (extension == ".obj")
                {
                    objPath = entry.path();
                    break;
                }
            }
        }
    }

    ifstream file(objPath);

    if (!file)
    {
        cerr << "OBJ error: "
             << objPath << endl;

        return model;
    }

    vector<Vec3> vertices;
    vector<Vec3> uvCoords;
    vector<Vec3> normals;
    vector<FaceIndex> faces;

    string line;

    while (getline(file, line))
    {
        istringstream stream(line);

        string type;
        stream >> type;

        if (type == "v")
        {
            Vec3 v{};

            if (stream >> v.x >> v.y >> v.z)
                vertices.push_back(v);
        }
        else if (type == "vt")
        {
            Vec3 uv{};

            if (stream >> uv.x >> uv.y)
                uvCoords.push_back(uv);
        }
        else if (type == "vn")
        {
            Vec3 normal{};

            if (stream >>
                normal.x >>
                normal.y >>
                normal.z)
            {
                normals.push_back(normal);
            }
        }
        else if (type == "f")
        {
            vector<FaceIndex> face;
            string token;

            while (stream >> token)
            {
                if (token[0] == '#')
                    break;

                face.push_back(
                    parseFace(
                        token,
                        int(vertices.size()),
                        int(uvCoords.size()),
                        int(normals.size())
                    )
                );
            }

            for (size_t i = 1;
                 i + 1 < face.size();
                 i++)
            {
                faces.push_back(face[0]);
                faces.push_back(face[i]);
                faces.push_back(face[i + 1]);
            }
        }
    }

    if (vertices.empty() ||
        faces.empty())
    {
        cerr << "Invalid OBJ: "
             << objPath << endl;

        return model;
    }

    Vec3 minV = vertices[0];
    Vec3 maxV = vertices[0];

    for (const Vec3& v : vertices)
    {
        minV.x = min(minV.x, v.x);
        minV.y = min(minV.y, v.y);
        minV.z = min(minV.z, v.z);

        maxV.x = max(maxV.x, v.x);
        maxV.y = max(maxV.y, v.y);
        maxV.z = max(maxV.z, v.z);
    }

    Vec3 center = {
        (minV.x + maxV.x) / 2,
        (minV.y + maxV.y) / 2,
        (minV.z + maxV.z) / 2
    };

    float diameter = max(
        maxV.x - minV.x,
        maxV.z - minV.z
    );

    float height =
        maxV.y - minV.y;

    float scale = 1.0f;

    if (mannequin)
    {
        if (height <= 0.00001f)
            return model;

        scale =
            mannequinHeight / height;

        center.y = minV.y;
    }
    else
    {
        if (diameter <= 0.00001f)
            return model;

        scale =
            donutDiameter / diameter;

        model.textureID =
            loadTexture(
                folder + "/texture.png"
            );

        if (!model.textureID)
            return model;
    }

    model.displayList = glGenLists(1);

    if (!model.displayList)
    {
        if (model.textureID)
        {
            glDeleteTextures(
                1, &model.textureID
            );

            model.textureID = 0;
        }

        return model;
    }

    glNewList(
        model.displayList,
        GL_COMPILE
    );

    glBegin(GL_TRIANGLES);

    for (size_t j = 0;
         j + 2 < faces.size();
         j += 3)
    {
        bool valid = true;

        for (size_t k = j;
             k < j + 3;
             k++)
        {
            int index =
                faces[k].vertex;

            if (index < 0 ||
                index >= int(vertices.size()))
            {
                valid = false;
            }
        }

        if (!valid)
            continue;

        Vec3 a =
            vertices[faces[j].vertex];

        Vec3 b =
            vertices[faces[j + 1].vertex];

        Vec3 c =
            vertices[faces[j + 2].vertex];

        Vec3 faceNormal = normalize(
            crossProduct(
                subtract(b, a),
                subtract(c, a)
            )
        );

        for (size_t k = j;
             k < j + 3;
             k++)
        {
            FaceIndex index = faces[k];

            Vec3 v =
                vertices[index.vertex];

            Vec3 normal = faceNormal;

            if (index.normal >= 0 &&
                index.normal <
                int(normals.size()))
            {
                normal = normalize(
                    normals[index.normal]
                );
            }

            if (mannequin)
            {
                float shade = clamp(
                    0.48f +
                    abs(normal.y) * 0.22f +
                    abs(normal.x) * 0.15f +
                    abs(normal.z) * 0.10f,
                    0.0f,
                    1.0f
                );

                glColor3f(
                    0.83f * shade,
                    0.81f * shade,
                    0.77f * shade
                );
            }
            else
            {
                if (index.uv >= 0 &&
                    index.uv <
                    int(uvCoords.size()))
                {
                    Vec3 uv =
                        uvCoords[index.uv];

                    glTexCoord2f(
                        uv.x, uv.y
                    );
                }
                else
                {
                    glTexCoord2f(0, 0);
                }
            }

            glNormal3f(
                normal.x,
                normal.y,
                normal.z
            );

            glVertex3f(
                (v.x - center.x) * scale,
                (v.y - center.y) * scale,
                (v.z - center.z) * scale
            );
        }
    }

    glEnd();
    glEndList();

    cout << "Model loaded: "
         << objPath << endl;

    return model;
}

// ========================================
// 30. 도넛 렌더링
// ========================================

void drawDonut(
    const Model& model,
    Vec3 position,
    int index,
    double time)
{
    if (!model.displayList)
        return;

    glEnable(GL_TEXTURE_2D);

    glBindTexture(
        GL_TEXTURE_2D,
        model.textureID
    );

    glTexEnvi(
        GL_TEXTURE_ENV,
        GL_TEXTURE_ENV_MODE,
        GL_MODULATE
    );

    float brightness = clamp(
        getBrightness(
            position.x,
            waterHeight,
            position.z
        ) + 0.25f,
        0.55f,
        1.0f
    );

    glColor3f(
        brightness,
        brightness,
        brightness
    );

    float phase =
        index * 1.7f;

    float floating =
        0.025f *
        sin(time * 1.5f + phase);

    float driftX =
        0.025f *
        sin(time * 0.65f + phase);

    float driftZ =
        0.025f *
        cos(time * 0.55f + phase);

    float tiltX =
        3.0f *
        sin(time * 1.2f + phase);

    float tiltZ =
        2.5f *
        cos(time * 0.9f + phase);

    glPushMatrix();

    glTranslatef(
        position.x + driftX,
        waterHeight + 0.04f + floating,
        position.z + driftZ
    );

    glRotatef(tiltX, 1, 0, 0);
    glRotatef(tiltZ, 0, 0, 1);

    glRotatef(
        index * 63.0f + time * 3.0f,
        0, 1, 0
    );

    glCallList(model.displayList);

    glPopMatrix();

    glDisable(GL_TEXTURE_2D);
}

// ========================================
// 31. 마네킹 렌더링
// ========================================

void drawMannequins(
    const Model& model)
{
    if (!model.displayList)
        return;

    glDisable(GL_TEXTURE_2D);

    for (const Mannequin& m : mannequins)
    {
        glPushMatrix();

        glTranslatef(
            m.x,
            0.0f,
            m.z
        );

        glRotatef(
            m.rotation,
            0, 1, 0
        );

        glCallList(model.displayList);

        glPopMatrix();
    }
}

// ========================================
// 32. 벽 충돌 검사
// ========================================

bool hitWall(
    float x,
    float z,
    const Wall& wall,
    float radius = 0.28f)
{
    float nearestX = clamp(
        x,
        wall.x - wall.width / 2,
        wall.x + wall.width / 2
    );

    float nearestZ = clamp(
        z,
        wall.z - wall.depth / 2,
        wall.z + wall.depth / 2
    );

    float dx = x - nearestX;
    float dz = z - nearestZ;

    return dx * dx + dz * dz <
        radius * radius;
}


// FINAL_POOL_PHYSICS

struct FloatingVelocity
{
    float x = 0.0f;
    float z = 0.0f;
};

Vec3 beachBallPositions[10] = {
    {3.0f, 0, 9.5f},
    {9.0f, 0, 4.5f},
    {14.0f, 0, 10.0f},
    {5.0f, 0, 17.0f},
    {17.5f, 0, 18.0f},
    {10.5f, 0, 28.5f},
    {3.5f, 0, 38.0f},
    {15.0f, 0, 39.0f},
    {7.5f, 0, 39.5f},
    {17.0f, 0, 39.5f}
};

FloatingVelocity beachBallVelocity[10];

vector<FloatingVelocity> donutVelocity(
    donutPositions.size()
);

float beachBallSpin[10] = {};

bool floatingPositionClear(
    float x, float z, float radius)
{
    if (x < radius + 0.25f ||
        x > roomWidth - radius - 0.25f ||
        z < radius + 0.25f ||
        z > roomDepth - 14.0f - radius)
    {
        return false;
    }

    if (floorHeight(x, z) >= waterHeight)
        return false;

    for (const Wall& wall : walls)
    {
        if (hitWall(x, z, wall, radius))
            return false;
    }

    if (hitWall(x, z, getExitDoor(), radius))
        return false;

    return true;
}

bool floatingObjectClear(
    const Vec3& object,
    float x, float z, float radius)
{
    if (!floatingPositionClear(x, z, radius))
        return false;

    for (int i = 0; i < 10; ++i)
    {
        const Vec3& other = beachBallPositions[i];

        if (&object == &other)
            continue;

        float dx = x - other.x;
        float dz = z - other.z;
        float r = radius + 0.225f;

        if (dx * dx + dz * dz < r * r)
            return false;
    }

    for (int i = 0; i < int(donutPositions.size()); ++i)
    {
        if (chocolateFound && i == chocolateIndex)
            continue;

        const Vec3& other = donutPositions[i];

        if (&object == &other)
            continue;

        float dx = x - other.x;
        float dz = z - other.z;
        float r = radius + donutDiameter * 0.5f;

        if (dx * dx + dz * dz < r * r)
            return false;
    }

    return true;
}

bool pushFloatingObject(
    Vec3& object,
    FloatingVelocity& velocity,
    float radius,
    float nextX,
    float nextZ,
    float strength)
{
    float dx = object.x - nextX;
    float dz = object.z - nextZ;

    float distance = sqrt(dx * dx + dz * dz);

    float minimum = playerRadius + radius + 0.025f;

    if (distance >= minimum)
        return true;

    if (distance < 0.0001f)
        return false;

    float nx = dx / distance;
    float nz = dz / distance;

    float push = minimum - distance + 0.015f;

    float targetX = object.x + nx * push;
    float targetZ = object.z + nz * push;

    if (!floatingObjectClear(
        object, targetX, targetZ, radius))
    {
        return false;
    }

    object.x = targetX;
    object.z = targetZ;

    velocity.x = nx * strength;
    velocity.z = nz * strength;

    return true;
}

bool checkFloatingCollision(float x, float z)
{
    for (int i = 0; i < 10; ++i)
    {
        if (!pushFloatingObject(
            beachBallPositions[i],
            beachBallVelocity[i],
            0.225f,
            x, z, 1.35f))
        {
            return false;
        }
    }

    for (int i = 0; i < int(donutPositions.size()); ++i)
    {
        if (chocolateFound && i == chocolateIndex)
            continue;

        if (!pushFloatingObject(
            donutPositions[i],
            donutVelocity[i],
            donutDiameter * 0.5f,
            x, z, 0.55f))
        {
            return false;
        }
    }

    return true;
}

void updateFloatingObject(
    Vec3& object,
    FloatingVelocity& velocity,
    float radius,
    float dt,
    float resistance)
{
    float nextX = object.x + velocity.x * dt;
    float nextZ = object.z + velocity.z * dt;

    auto clear = [&](float x, float z)
    {
        float dx = x - playerX;
        float dz = z - playerZ;
        float r = playerRadius + radius;

        return dx * dx + dz * dz >= r * r
            && floatingObjectClear(
                object, x, z, radius
            );
    };

    if (clear(nextX, object.z))
        object.x = nextX;
    else
        velocity.x *= -0.35f;

    if (clear(object.x, nextZ))
        object.z = nextZ;
    else
        velocity.z *= -0.35f;

    float damping = exp(-resistance * dt);

    velocity.x *= damping;
    velocity.z *= damping;

    if (abs(velocity.x) < 0.005f)
        velocity.x = 0;

    if (abs(velocity.z) < 0.005f)
        velocity.z = 0;
}

void updateFloatingObjects(float dt)
{
    if (gameEnding || gameEnded)
        return;

    for (int i = 0; i < 10; ++i)
    {
        float speed = sqrt(
            beachBallVelocity[i].x *
            beachBallVelocity[i].x +
            beachBallVelocity[i].z *
            beachBallVelocity[i].z
        );

        beachBallSpin[i] +=
            speed * dt * 180.0f / (PI * 0.225f);

        updateFloatingObject(
            beachBallPositions[i],
            beachBallVelocity[i],
            0.225f,
            dt,
            2.0f
        );
    }

    for (int i = 0; i < int(donutPositions.size()); ++i)
    {
        if (chocolateFound && i == chocolateIndex)
            continue;

        updateFloatingObject(
            donutPositions[i],
            donutVelocity[i],
            donutDiameter * 0.5f,
            dt,
            3.0f
        );
    }
}


bool canMove(float x, float z)
{
    // 길어진 미끄럼틀과의 충돌
    if (z > roomDepth - 14.0f - playerRadius)
        return false;

    if (x < playerRadius ||
        z < playerRadius ||
        z > roomDepth - playerRadius)
    {
        return false;
    }

    if (x > roomWidth - playerRadius)
    {
        if (!isDoorOpen() ||
            abs(z - exitZ) > 0.65f ||
            x > roomWidth + 1.0f)
        {
            return false;
        }
    }

    for (const Wall& wall : walls)
    {
        if (hitWall(x, z, wall))
            return false;
    }

    if (hitWall(x, z, getExitDoor()))
        return false;

    return checkFloatingCollision(x, z);
}


// ========================================
// 33. 도넛 획득
// ========================================

bool canCollect(Vec3 position)
{
    float dx =
        position.x - playerX;

    float dz =
        position.z - playerZ;

    float distance =
        sqrt(dx * dx + dz * dz);

    if (distance > 1.7f)
        return false;

    for (const Wall& wall : walls)
    {
        if (segmentHitsWall(
            playerX,
            playerZ,
            position.x,
            position.z,
            wall))
        {
            return false;
        }
    }

    return true;
}

int getNearbyDonut()
{
    int nearest = -1;

    float nearestDistance = 100.0f;

    for (int i = 0;
         i < int(donutPositions.size());
         i++)
    {
        if (chocolateFound &&
            i == chocolateIndex)
        {
            continue;
        }

        if (!canCollect(
            donutPositions[i]))
        {
            continue;
        }

        float dx =
            donutPositions[i].x - playerX;

        float dz =
            donutPositions[i].z - playerZ;

        float distance =
            sqrt(dx * dx + dz * dz);

        if (distance < nearestDistance)
        {
            nearestDistance = distance;
            nearest = i;
        }
    }

    return nearest;
}

void showMessage(
    const string& text,
    double duration)
{
    message = text;

    messageUntil =
        glfwGetTime() + duration;
}

// ========================================
// 34. 마우스 시점
// ========================================

void mouseCallback(
    GLFWwindow* window,
    double xpos,
    double ypos)
{
    if (gameEnding || gameEnded)
        return;

    if (firstMouse)
    {
        lastMouseX = xpos;
        lastMouseY = ypos;

        firstMouse = false;
    }

    float dx =
        xpos - lastMouseX;

    float dy =
        ypos - lastMouseY;

    lastMouseX = xpos;
    lastMouseY = ypos;

    yaw += dx * mouseSensitivity;
    pitch += dy * mouseSensitivity;

    pitch = clamp(
        pitch, -85.0f, 85.0f
    );
}

// ========================================
// 35. 플레이어 이동
// ========================================

void processInput(
    GLFWwindow* window,
    float dt)
{
    isMoving = false;

    if (gameEnding || gameEnded)
        return;

    float oldX = playerX;
    float oldZ = playerZ;

    float angle =
        yaw * PI / 180.0f;

    float forwardX = sin(angle);
    float forwardZ = -cos(angle);

    float rightX = cos(angle);
    float rightZ = sin(angle);

    float dx = 0;
    float dz = 0;

    if (glfwGetKey(
        window, GLFW_KEY_W
    ) == GLFW_PRESS)
    {
        dx += forwardX;
        dz += forwardZ;
    }

    if (glfwGetKey(
        window, GLFW_KEY_S
    ) == GLFW_PRESS)
    {
        dx -= forwardX;
        dz -= forwardZ;
    }

    if (glfwGetKey(
        window, GLFW_KEY_A
    ) == GLFW_PRESS)
    {
        dx -= rightX;
        dz -= rightZ;
    }

    if (glfwGetKey(
        window, GLFW_KEY_D
    ) == GLFW_PRESS)
    {
        dx += rightX;
        dz += rightZ;
    }

    float length =
        sqrt(dx * dx + dz * dz);

    if (length > 0)
    {
        dx =
            dx / length *
            moveSpeed * dt;

        dz =
            dz / length *
            moveSpeed * dt;
    }

    if (canMove(
        playerX + dx, playerZ))
    {
        playerX += dx;
    }

    if (canMove(
        playerX, playerZ + dz))
    {
        playerZ += dz;
    }

    playerY += (
        1.65f + floorHeight(playerX, playerZ) - playerY
    ) * min(1.0f, dt * 12.0f);

    float movedX =
        playerX - oldX;

    float movedZ =
        playerZ - oldZ;

    isMoving =
        sqrt(
            movedX * movedX +
            movedZ * movedZ
        ) > 0.0001f;

    static bool previousE = false;

    bool currentE =
        glfwGetKey(
            window, GLFW_KEY_E
        ) == GLFW_PRESS;

    if (currentE && !previousE)
    {
        int nearby =
            getNearbyDonut();

        if (!chocolateFound &&
            nearby == chocolateIndex)
        {
            chocolateFound = true;

            doorProgress = 0;

            showMessage(
                "EXIT UNLOCKED",
                3.0
            );
        }
        else if (!chocolateFound &&
                 nearby >= 0)
        {
            showMessage(
                "THIS IS NOT THE RIGHT DONUT",
                2.5
            );
        }
        else if (!chocolateFound &&
                 playerX > exitX - 2.5f &&
                 abs(playerZ - exitZ) < 1.5f)
        {
            showMessage(
                "THE EXIT IS LOCKED",
                2.5
            );
        }
    }

    previousE = currentE;

    if (isDoorOpen() &&
        playerX > exitX + 0.25f &&
        abs(playerZ - exitZ) < 0.65f)
    {
        gameEnding = true;

        endingProgress = 0;

        isMoving = false;
    }
}

// ========================================
// 36. 카메라 흔들림
// ========================================

void updateCameraBob(float dt)
{
    if (isMoving)
    {
        cameraBobTime += dt * 9.0f;

        cameraBobAmount +=
            (1.0f - cameraBobAmount) *
            min(dt * 6.0f, 1.0f);
    }
    else
    {
        cameraBobAmount +=
            (0.0f - cameraBobAmount) *
            min(dt * 6.0f, 1.0f);
    }
}

// ========================================
// 37. 엔딩
// ========================================

void updateEnding(
    GLFWwindow* window,
    float dt)
{
    if (!gameEnding || gameEnded)
        return;

    endingProgress +=
        dt / endingDuration;

    endingProgress = clamp(
        endingProgress,
        0.0f,
        1.0f
    );

    if (endingProgress >= 1.0f)
    {
        gameEnded = true;

        ripples.clear();

        glfwSetInputMode(
            window,
            GLFW_CURSOR,
            GLFW_CURSOR_NORMAL
        );
    }
}

// ========================================
// 38. 화면 효과
// ========================================

void beginOverlay()
{
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_FOG);
    glDisable(GL_TEXTURE_2D);

    glDepthMask(GL_FALSE);

    glEnable(GL_BLEND);

    glBlendFunc(
        GL_SRC_ALPHA,
        GL_ONE_MINUS_SRC_ALPHA
    );

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    glOrtho(
        -1, 1,
        -1, 1,
        -1, 1
    );

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();
}

void endOverlay()
{
    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);

    glDisable(GL_BLEND);
    glDepthMask(GL_TRUE);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FOG);
}

// ========================================
// 39. 비네팅
// ========================================

void drawVignette()
{
    beginOverlay();

    const int gridSize = 32;

    auto vertex = [&](float x, float y)
    {
        float distance =
            sqrt(x * x + y * y);

        float edge = clamp(
            (distance - 0.40f) / 0.85f,
            0.0f,
            1.0f
        );

        float alpha =
            smoothStep(edge) * 0.38f;

        glColor4f(0, 0, 0, alpha);

        glVertex2f(x, y);
    };

    glBegin(GL_QUADS);

    for (int i = 0;
         i < gridSize;
         i++)
    {
        for (int j = 0;
             j < gridSize;
             j++)
        {
            float x1 =
                -1.0f + 2.0f * i / gridSize;

            float x2 =
                -1.0f +
                2.0f * (i + 1) / gridSize;

            float y1 =
                -1.0f + 2.0f * j / gridSize;

            float y2 =
                -1.0f +
                2.0f * (j + 1) / gridSize;

            vertex(x1, y1);
            vertex(x2, y1);
            vertex(x2, y2);
            vertex(x1, y2);
        }
    }

    glEnd();

    endOverlay();
}

// ========================================
// 40. 검은 화면 페이드아웃
// ========================================

void drawEndingFade()
{
    if (!gameEnding)
        return;

    beginOverlay();

    glColor4f(
        0, 0, 0,
        smoothStep(endingProgress)
    );

    glBegin(GL_QUADS);

    glVertex2f(-1, -1);
    glVertex2f(1, -1);
    glVertex2f(1, 1);
    glVertex2f(-1, 1);

    glEnd();

    endOverlay();
}

// ========================================
// 41. UI 글꼴
// ========================================

map<char, array<int, 7>> font = {

    {'A',{14,17,17,31,17,17,17}},
    {'B',{30,17,17,30,17,17,30}},
    {'C',{14,17,16,16,16,17,14}},
    {'D',{30,17,17,17,17,17,30}},
    {'E',{31,16,16,30,16,16,31}},
    {'F',{31,16,16,30,16,16,16}},
    {'G',{14,17,16,23,17,17,15}},
    {'H',{17,17,17,31,17,17,17}},
    {'I',{31,4,4,4,4,4,31}},
    {'J',{7,2,2,2,18,18,12}},
    {'K',{17,18,20,24,20,18,17}},
    {'L',{16,16,16,16,16,16,31}},
    {'M',{17,27,21,21,17,17,17}},
    {'N',{17,25,21,19,17,17,17}},
    {'O',{14,17,17,17,17,17,14}},
    {'P',{30,17,17,30,16,16,16}},
    {'Q',{14,17,17,17,21,18,13}},
    {'R',{30,17,17,30,20,18,17}},
    {'S',{15,16,16,14,1,1,30}},
    {'T',{31,4,4,4,4,4,4}},
    {'U',{17,17,17,17,17,17,14}},
    {'V',{17,17,17,17,17,10,4}},
    {'W',{17,17,17,21,21,21,10}},
    {'X',{17,17,10,4,10,17,17}},
    {'Y',{17,17,10,4,4,4,4}},
    {'Z',{31,1,2,4,8,16,31}},

    {'0',{14,17,19,21,25,17,14}},
    {'1',{4,12,4,4,4,4,14}},
    {'2',{14,17,1,2,4,8,31}},
    {'3',{30,1,1,14,1,1,30}},
    {'4',{2,6,10,18,31,2,2}},
    {'5',{31,16,16,30,1,1,30}},
    {'6',{14,16,16,30,17,17,14}},
    {'7',{31,1,2,4,8,8,8}},
    {'8',{14,17,17,14,17,17,14}},
    {'9',{14,17,17,15,1,1,14}},

    {' ',{0,0,0,0,0,0,0}},
    {'-',{0,0,0,31,0,0,0}},
    {':',{0,4,4,0,4,4,0}}
};

void drawText(
    const string& text,
    float x,
    float y,
    float size,
    int width,
    int height,
    Vec3 color)
{
    float sx =
        size * 2.0f / width;

    float sy =
        size * 2.0f / height;

    glColor3f(
        color.x,
        color.y,
        color.z
    );

    glBegin(GL_QUADS);

    for (char c : text)
    {
        auto it = font.find(c);

        if (it != font.end())
        {
            for (int row = 0;
                 row < 7;
                 row++)
            {
                for (int col = 0;
                     col < 5;
                     col++)
                {
                    if (it->second[row] &
                        (1 << (4 - col)))
                    {
                        float px =
                            x + col * sx;

                        float py =
                            y - row * sy;

                        glVertex2f(px, py);

                        glVertex2f(
                            px + sx, py
                        );

                        glVertex2f(
                            px + sx, py - sy
                        );

                        glVertex2f(
                            px, py - sy
                        );
                    }
                }
            }
        }

        x += 6.0f * sx;
    }

    glEnd();
}

void drawCenteredText(
    const string& text,
    float y,
    float size,
    int width,
    int height,
    Vec3 color)
{
    float textWidth =
        text.size() * 6.0f *
        size * 2.0f / width;

    drawText(
        text,
        -textWidth / 2.0f,
        y,
        size,
        width,
        height,
        color
    );
}

// ========================================
// 42. 게임 UI
// ========================================

void drawUI(
    int width,
    int height,
    double time)
{
    if (gameEnding || gameEnded)
        return;

    beginOverlay();

    drawText(
        "POOLROOMS",
        -0.95f, 0.92f,
        3.0f,
        width, height,
        {0.82f, 0.88f, 0.92f}
    );

    if (!chocolateFound)
    {
        drawText(
            "FIND THE CHOCOLATE DONUT",
            -0.95f, 0.80f,
            2.0f,
            width, height,
            {0.75f, 0.80f, 0.85f}
        );

        drawText(
            "EXIT LOCKED",
            -0.95f, 0.72f,
            2.0f,
            width, height,
            {0.85f, 0.25f, 0.25f}
        );
    }
    else
    {
        drawText(
            "FIND THE EXIT",
            -0.95f, 0.80f,
            2.0f,
            width, height,
            {0.75f, 0.85f, 0.80f}
        );

        drawText(
            isDoorOpen() ?
                "EXIT UNLOCKED" :
                "EXIT OPENING",
            -0.95f, 0.72f,
            2.0f,
            width, height,
            {0.20f, 0.85f, 0.40f}
        );
    }

    glColor4f(
        0.85f,
        0.90f,
        0.95f,
        0.8f
    );

    glBegin(GL_LINES);

    glVertex2f(-0.009f, 0);
    glVertex2f(0.009f, 0);

    glVertex2f(0, -0.013f);
    glVertex2f(0, 0.013f);

    glEnd();

    if (getNearbyDonut() >= 0)
    {
        drawCenteredText(
            "PRESS E TO INTERACT",
            -0.22f,
            2.5f,
            width, height,
            {0.90f, 0.90f, 0.90f}
        );
    }

    if (time < messageUntil)
    {
        drawCenteredText(
            message,
            -0.42f,
            2.5f,
            width, height,
            {0.90f, 0.90f, 0.90f}
        );
    }

    drawText(
        "WASD MOVE  E INTERACT",
        -0.95f, -0.88f,
        2.0f,
        width, height,
        {0.60f, 0.68f, 0.75f}
    );

    endOverlay();
}

// ========================================
// 43. 안개 효과
// ========================================

void setupFog()
{
    GLfloat fogColor[] = {
        0.025f,
        0.045f,
        0.065f,
        1.0f
    };

    glEnable(GL_FOG);

    glFogi(
        GL_FOG_MODE,
        GL_LINEAR
    );

    glFogfv(
        GL_FOG_COLOR,
        fogColor
    );

    glFogf(GL_FOG_START, 3.0f);
    glFogf(GL_FOG_END, 30.0f);

    glHint(
        GL_FOG_HINT,
        GL_NICEST
    );
}

// ========================================
// 44. 모델 자원 정리
// ========================================

void deleteModel(Model& model)
{
    if (model.displayList)
    {
        glDeleteLists(
            model.displayList, 1
        );

        model.displayList = 0;
    }

    if (model.textureID)
    {
        glDeleteTextures(
            1, &model.textureID
        );

        model.textureID = 0;
    }
}

// ========================================
// 45. MAIN
// ========================================


// ========================================
// BEACH BALLS
// ========================================


void drawBeachBalls(Model& ball, float time)
{
    if (!ball.displayList)
        return;

    for (int i = 0; i < 10; ++i)
    {
        float phase = i * 1.73f;

        float x = beachBallPositions[i].x;
        float z = beachBallPositions[i].z;

        float y = waterHeight + 0.12f
            + 0.018f * sin(time * 1.4f + phase);

        float brightness = clamp(
            getBrightness(x, y, z) + 0.12f,
            0.005f, 0.85f
        );

        glPushMatrix();

        glTranslatef(x, y, z);

        glRotatef(
            i * 37.0f + time * 2.0f,
            0, 1, 0
        );

        glRotatef(
            beachBallSpin[i] + 12.0f,
            1, 0, 0
        );

        float scale = 0.45f / donutDiameter;

        glScalef(scale, scale, scale);

        glColor3f(
            brightness,
            brightness,
            brightness
        );

        if (ball.textureID)
        {
            glEnable(GL_TEXTURE_2D);

            glBindTexture(
                GL_TEXTURE_2D,
                ball.textureID
            );

            glTexEnvi(
                GL_TEXTURE_ENV,
                GL_TEXTURE_ENV_MODE,
                GL_MODULATE
            );
        }

        glCallList(ball.displayList);

        glDisable(GL_TEXTURE_2D);

        glPopMatrix();
    }

    glColor3f(1, 1, 1);
}





void drawLightAtmosphere(double time)
{
    float power = globalPower(time);

    float totalLight = 0.0f;
    float activeLight = 0.0f;

    for (int i = 0; i < int(lights.size()); ++i)
    {
        float dx = playerX - lights[i].x;
        float dz = playerZ - lights[i].z;

        float distanceSquared =
            dx * dx + dz * dz;

        float influence =
            exp(-distanceSquared / 30.0f);

        totalLight +=
            lights[i].intensity * influence;

        activeLight +=
            getLightIntensity(i, time) * influence;
    }

    float ratio = 1.0f;

    if (totalLight > 0.001f)
    {
        ratio = clamp(
            activeLight / totalLight,
            0.0f, 1.0f
        );
    }

    // 주변 조명이 꺼질 때 화면도 어두워짐
    float darkness =
        (1.0f - ratio) * 0.80f;

    // 전체 소등 시 화면 전체가 거의 검게 변함
    if (power <= 0.0f)
    {
        darkness = 0.985f;
    }
    else
    {
        darkness = max(
            darkness,
            (1.0f - power) * 0.90f
        );
    }

    darkness = clamp(
        darkness, 0.0f, 0.985f
    );

    beginOverlay();

    glColor4f(
        0.0f, 0.002f, 0.003f,
        darkness
    );

    glBegin(GL_QUADS);

    glVertex2f(-1, -1);
    glVertex2f( 1, -1);
    glVertex2f( 1,  1);
    glVertex2f(-1,  1);

    glEnd();

    endOverlay();
}



int main()
{
    setExecutableDirectory();

    if (!glfwInit())
    {
        cerr << "GLFW initialization failed."
             << endl;

        return -1;
    }

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR, 2
    );

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR, 1
    );

    GLFWwindow* window =
        glfwCreateWindow(
            1200,
            800,
            "POOLROOMS",
            nullptr,
            nullptr
        );

    if (!window)
    {
        cerr << "Window creation failed."
             << endl;

        glfwTerminate();

        return -1;
    }

    glfwMakeContextCurrent(window);

    glfwSwapInterval(1);

    glfwSetInputMode(
        window,
        GLFW_CURSOR,
        GLFW_CURSOR_DISABLED
    );

    glfwSetCursorPosCallback(
        window,
        mouseCallback
    );

    glEnable(GL_DEPTH_TEST);

    glDisable(GL_CULL_FACE);
    glDisable(GL_LIGHTING);

    glShadeModel(GL_SMOOTH);

    setupFog();

    // 도넛 모델

    Model strawberry =
        loadModel("models/strawberry");

    Model chocolate =
        loadModel("models/chocolate");

    if (!strawberry.displayList ||
        !chocolate.displayList)
    {
        cerr << "Cannot load donut models."
             << endl;

        deleteModel(strawberry);
        deleteModel(chocolate);

        glfwDestroyWindow(window);
        glfwTerminate();

        return -1;
    }

    // 마네킹 모델

    

    

    // 초코 도넛 랜덤 위치

    random_device rd;

    mt19937 generator(rd());

    uniform_int_distribution<int>
        distribution(
            0,
            int(donutPositions.size()) - 1
        );

    chocolateIndex =
        distribution(generator);

    // 미로 Display List

    
    Model beachBall = loadModel("models/model");

    if (!beachBall.displayList)
    {
        cerr << "Cannot load beach ball model."
             << endl;
    }

    GLuint roomList = glGenLists(1);


    glNewList(
        roomList,
        GL_COMPILE
    );

    drawRoom();

    glEndList();

    // 수면 Display List

    GLuint waterList = glGenLists(1);

    glNewList(
        waterList,
        GL_COMPILE
    );

    drawWater();

    glEndList();

    // ====================================
    // 사운드 시작
    // ====================================

    initializeAudio();

    double lastTime = glfwGetTime();

    // ====================================
    // 게임 반복문
    // ====================================

        while (!glfwWindowShouldClose(window))
    {
        // ESC 키를 누르면 게임 종료
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
            break;
        }
    // 기존 코드 그대로 유지
        double currentTime =
            glfwGetTime();

        float dt = float(
            currentTime - lastTime
        );

        lastTime = currentTime;

        dt = clamp(
            dt, 0.0f, 0.05f
        );

        int width, height;

        glfwGetFramebufferSize(
            window,
            &width,
            &height
        );

        if (width <= 0 ||
            height <= 0)
        {
            isMoving = false;

            updateAudio(0.0f);

            glfwWaitEventsTimeout(0.05);

            continue;
        }

        glViewport(
            0, 0, width, height
        );

        // 게임 상태 업데이트

        processInput(window, dt);
        updateFloatingObjects(dt);

        updateDoor(dt);
        updateEnding(window, dt);

        // 사운드 업데이트

        updateAudio(dt);

        // 엔딩 이후 검은 화면

        if (gameEnded)
        {
            glClearColor(0, 0, 0, 1);

            glClear(
                GL_COLOR_BUFFER_BIT |
                GL_DEPTH_BUFFER_BIT
            );

            glfwSwapBuffers(window);
            glfwPollEvents();

            continue;
        }

        updateRipples(dt);
        updateCameraBob(dt);

        glClearColor(
            0.025f,
            0.045f,
            0.065f,
            1.0f
        );

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT
        );

        // 원근 투영

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();

        float aspect =
            float(width) / height;

        float nearPlane = 0.05f;

        float top =
            nearPlane *
            tan(70.0f * PI / 360.0f);

        glFrustum(
            -top * aspect,
            top * aspect,
            -top,
            top,
            nearPlane,
            100.0f
        );

        // 1인칭 카메라

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();

        float bobY =
            sin(cameraBobTime) *
            0.025f *
            cameraBobAmount;

        float bobSide =
            sin(cameraBobTime * 0.5f) *
            0.012f *
            cameraBobAmount;

        float angle =
            yaw * PI / 180.0f;

        float bobX =
            cos(angle) * bobSide;

        float bobZ =
            sin(angle) * bobSide;

        glRotatef(
            pitch, 1, 0, 0
        );

        glRotatef(
            yaw, 0, 1, 0
        );

        glTranslatef(
            -(playerX + bobX),
            -(playerY + bobY),
            -(playerZ + bobZ)
        );

        // 미로 렌더링

        
        

        glCallList(roomList);


        drawCeilingLights(currentTime);

        drawExit();

        // 마네킹 4개

        

        // 도넛 5개

        for (int i = 0;
             i < int(donutPositions.size());
             i++)
        {
            if (chocolateFound &&
                i == chocolateIndex)
            {
                continue;
            }

            if (i == chocolateIndex)
            {
                drawDonut(
                    chocolate,
                    donutPositions[i],
                    i,
                    currentTime
                );
            }
            else
            {
                drawDonut(
                    strawberry,
                    donutPositions[i],
                    i,
                    currentTime
                );
            }
        }

        // 수면 및 물결

        
        drawBeachBalls(beachBall, currentTime);

        glCallList(waterList);


        drawAmbientWater(currentTime);

        drawRipples();

        // 화면 효과

        drawLightAtmosphere(currentTime);
        drawVignette();

        drawUI(
            width,
            height,
            currentTime
        );

        drawEndingFade();

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    // ====================================
    // 사운드 종료
    // ====================================

    shutdownAudio();

    // ====================================
    // 그래픽 자원 정리
    // ====================================

    
    deleteModel(beachBall);

    glDeleteLists(roomList, 1);

    glDeleteLists(waterList, 1);

    deleteModel(strawberry);
    deleteModel(chocolate);
    

    glfwDestroyWindow(window);

    glfwTerminate();

    return 0;
}