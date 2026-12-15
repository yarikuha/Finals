// 背景繪製模組：Pixel Night Sky（像素星空風）。
// 星星用簡單方塊繪製並隨時間閃爍；月亮用「大圓 + 底色圓挖掉」畫出新月。
#include "sky.h"
#include "raylib.h"
#include <math.h>
#include <stdbool.h>

#define SKY_WIDTH 800
#define SKY_HEIGHT 450
#define STAR_COUNT 90

// ---- Pixel Night Sky 調色盤 ----
#define COL_NIGHT (Color){ 0x12, 0x1B, 0x36, 255 }   // 午夜藍（主背景）
#define COL_STAR  (Color){ 0xFF, 0xE2, 0x9A, 255 }   // 星星黃（強調色）

typedef struct {
    float x, y;        // 位置
    float size;        // 方塊大小（像素風：2 或 3）
    float phase;       // 閃爍相位（讓每顆星不同步）
    float speed;       // 閃爍速度
} Star;

static Star stars[STAR_COUNT];
static bool skyReady = false;

// 簡易假隨機數（固定種子）：確保每次執行星星位置都一樣，方便測試。
static unsigned int rngState = 20261215u;
static float rng01(void)
{
    rngState = rngState * 1103515245u + 12345u;
    return (float)((rngState >> 8) & 0x7fffu) / 32767.0f;
}

void SkyInit(void)
{
    if (skyReady) return;
    for (int i = 0; i < STAR_COUNT; i++)
    {
        stars[i].x     = rng01() * (SKY_WIDTH - 4) + 2;
        stars[i].y     = rng01() * (SKY_HEIGHT - 4) + 2;
        stars[i].size  = (rng01() < 0.2f) ? 3.0f : 2.0f;   // 80% 小星、20% 大星
        stars[i].phase = rng01() * 6.2832f;
        stars[i].speed = 1.0f + rng01() * 2.0f;
    }
    skyReady = true;
}

void DrawNightSky(float dim)
{
    // 背景：午夜藍；dim 越大越暗（倒數畫面用）
    float k = 1.0f - 0.55f * dim;
    Color bg = {
        (unsigned char)(COL_NIGHT.r * k),
        (unsigned char)(COL_NIGHT.g * k),
        (unsigned char)(COL_NIGHT.b * k),
        255
    };
    ClearBackground(bg);

    // 閃爍星星：亮度隨時間正弦變化，呈現呼吸般閃爍
    float t = GetTime();
    for (int i = 0; i < STAR_COUNT; i++)
    {
        float twinkle = 0.5f + 0.5f * sinf(t * stars[i].speed + stars[i].phase);
        unsigned char a = (unsigned char)((0.35f + 0.65f * twinkle) * 255.0f * (1.0f - 0.5f * dim));
        Color c = { COL_STAR.r, COL_STAR.g, COL_STAR.b, a };
        DrawRectangle((int)stars[i].x, (int)stars[i].y, (int)stars[i].size, (int)stars[i].size, c);
    }

    // 像素月亮（新月）：先畫亮圓，再用背景色圓「挖掉」右上缺角
    int mx = 700, my = 80, mr = 34;
    Color moon = { 0xF5, 0xE6, 0xB8, (unsigned char)(255.0f * (1.0f - 0.4f * dim)) };
    DrawCircle(mx, my, mr, moon);
    DrawCircle(mx + 14, my - 8, mr - 4, bg);
    // 兩顆小坑洞（像素方塊），增加復古感
    Color crater = { 0xDD, 0xCC, 0x96, (unsigned char)(200.0f * (1.0f - 0.4f * dim)) };
    DrawRectangle(mx - 20, my - 4, 4, 4, crater);
    DrawRectangle(mx - 12, my + 10, 3, 3, crater);
}

void DrawSunriseSky(void)
{
    // 直向漸層：上方暖黃 → 下方橘色（用 10px 橫帶模擬，效能好又帶像素感）
    for (int y = 0; y < SKY_HEIGHT; y += 10)
    {
        float f = (float)y / SKY_HEIGHT;
        Color c = {
            255,
            (unsigned char)(200 - 70 * f),    // G：200 → 130
            (unsigned char)(120 - 50 * f),    // B：120 → 70
            255
        };
        DrawRectangle(0, y, SKY_WIDTH, 10, c);
    }

    // 像素太陽：從畫面下方升起（圓心在畫面外，只露出上半弧）
    int sx = SKY_WIDTH / 2, sy = SKY_HEIGHT + 40;
    DrawCircle(sx, sy, 150, (Color){ 255, 226, 154, 90 });    // 外圈光暈
    DrawCircle(sx, sy, 120, (Color){ 255, 226, 154, 255 });   // 太陽本體（星星黃）
    DrawCircle(sx, sy, 90,  (Color){ 255, 244, 205, 255 });   // 內圈高光

    // 兩朵像素雲（淺色方塊組合）
    Color cloud = { 0xFF, 0xF3, 0xD6, 210 };
    DrawRectangle(120, 90, 90, 14, cloud);
    DrawRectangle(140, 76, 50, 14, cloud);
    DrawRectangle(580, 120, 110, 14, cloud);
    DrawRectangle(605, 106, 60, 14, cloud);
}