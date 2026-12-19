// ShotZombie 喪屍射擊（許紘寧 負責）
//
// 規則：喪屍隨機從左側或右側出現，點對側 +1 分；點錯停頓 0.5 秒。
//       30 秒內達 25 分即過關（鬧鐘自動關掉）。
//       時間到未達標 → 顯示失敗訊息後自動重新來過（鬧鐘繼續響）。
//
// 操作：滑鼠點擊喪屍所在半屏，或按 ← / → 方向鍵。
#include "games/game.h"
#include "raylib.h"
#include <math.h>
#include <stdlib.h>

#define GAME_TIME     30.0f   // 每輪時間（秒）
#define TARGET_SCORE  25      // 過關所需分數
#define STUN_TIME     0.5f    // 點錯的停頓時間（秒）
#define SPAWN_MIN     0.25f   // 命中後，下一隻喪屍最短出現間隔（秒）
#define SPAWN_MAX     0.70f   // 命中後，下一隻喪屍最長出現間隔（秒）
#define LOST_PAUSE    1.5f    // 失敗訊息停留時間（秒）

typedef enum { SIDE_LEFT, SIDE_RIGHT } ZombieSide;

typedef struct {
    float      timeLeft;      // 剩餘時間
    int        score;         // 目前分數
    ZombieSide side;          // 喪屍出現側
    bool       visible;       // 喪屍目前是否在場
    float      spawnTimer;    // 喪屍出現倒數
    float      stunTimer;     // 點錯停頓倒數
    bool       won;           // 已過關
    bool       lost;          // 本輪失敗
    float      lostTimer;     // 失敗訊息倒數
    float      hitFlash;      // 命中閃爍特效倒數
    float      missFlash;     // 點錯閃爍特效倒數
} ZombieState;

static ZombieState g;
static Sound sfxHit, sfxMiss;

// ---------------------------------------------------------------------------
// 音效：程式產生，不需外部檔案（音訊裝置已由 AlarmInit 初始化）
// ---------------------------------------------------------------------------

// 命中：短促高音嗶聲
static Wave MakeHitWave(void)
{
    const unsigned int rate = 44100;
    const unsigned int n = (unsigned int)(rate * 0.08f);
    float *data = (float *)MemAlloc(n * sizeof(float));
    for (unsigned int i = 0; i < n; i++)
    {
        float t = (float)i / rate;
        float env = 1.0f - (float)i / n;
        data[i] = sinf(2.0f * PI * 1200.0f * t) * env * 0.35f;
    }
    Wave wave = { 0 };
    wave.frameCount = n;
    wave.sampleRate = rate;
    wave.sampleSize = 32;
    wave.channels = 1;
    wave.data = data;
    return wave;
}

// 點錯：低沉Buzz聲
static Wave MakeMissWave(void)
{
    const unsigned int rate = 44100;
    const unsigned int n = (unsigned int)(rate * 0.25f);
    float *data = (float *)MemAlloc(n * sizeof(float));
    for (unsigned int i = 0; i < n; i++)
    {
        float t = (float)i / rate;
        float env = 1.0f - (float)i / n;
        float sq = (sinf(2.0f * PI * 140.0f * t) >= 0.0f) ? 1.0f : -1.0f;
        data[i] = sq * env * 0.3f;
    }
    Wave wave = { 0 };
    wave.frameCount = n;
    wave.sampleRate = rate;
    wave.sampleSize = 32;
    wave.channels = 1;
    wave.data = data;
    return wave;
}

// ---------------------------------------------------------------------------
// 遊戲邏輯
// ---------------------------------------------------------------------------

static void ResetRound(void)
{
    g.timeLeft = GAME_TIME;
    g.score = 0;
    g.side = (GetRandomValue(0, 1) == 0) ? SIDE_LEFT : SIDE_RIGHT;
    g.visible = true;
    g.spawnTimer = 0.0f;
    g.stunTimer = 0.0f;
    g.won = false;
    g.lost = false;
    g.lostTimer = 0.0f;
    g.hitFlash = 0.0f;
    g.missFlash = 0.0f;
}

static void Init(void)
{
    Wave w = MakeHitWave();
    sfxHit = LoadSoundFromWave(w);
    UnloadWave(w);
    w = MakeMissWave();
    sfxMiss = LoadSoundFromWave(w);
    UnloadWave(w);
    SetSoundVolume(sfxHit, 0.5f);
    SetSoundVolume(sfxMiss, 0.5f);
    ResetRound();
}

// 玩家射擊某一側
static void Shoot(ZombieSide shot)
{
    if (g.stunTimer > 0.0f) return;   // 停頓中無法射擊
    if (!g.visible) return;           // 喪屍還沒出現，不計罰

    if (shot == g.side)
    {
        // 命中：+1 分，喪屍消失，稍後隨機側重生
        g.score++;
        g.hitFlash = 0.15f;
        PlaySound(sfxHit);
        if (g.score >= TARGET_SCORE)
        {
            g.won = true;
            return;
        }
        g.visible = false;
        g.spawnTimer = SPAWN_MIN + (float)rand() / RAND_MAX * (SPAWN_MAX - SPAWN_MIN);
        g.side = (GetRandomValue(0, 1) == 0) ? SIDE_LEFT : SIDE_RIGHT;
    }
    else
    {
        // 點錯：停頓 0.5 秒
        g.stunTimer = STUN_TIME;
        g.missFlash = 0.3f;
        PlaySound(sfxMiss);
    }
}

static void Update(float dt)
{
    if (g.won) return;

    if (g.lost)
    {
        g.lostTimer -= dt;
        if (g.lostTimer <= 0.0f) ResetRound();   // 自動重新來過
        return;
    }

    // 特效倒數
    if (g.hitFlash > 0.0f)  g.hitFlash -= dt;
    if (g.missFlash > 0.0f) g.missFlash -= dt;

    // 計時
    g.timeLeft -= dt;
    if (g.timeLeft <= 0.0f)
    {
        g.timeLeft = 0.0f;
        g.lost = true;
        g.lostTimer = LOST_PAUSE;
        return;
    }

    // 喪屍出現倒數
    if (!g.visible)
    {
        g.spawnTimer -= dt;
        if (g.spawnTimer <= 0.0f) g.visible = true;
    }

    // 停頓中：無法操作（但計時繼續）
    if (g.stunTimer > 0.0f)
    {
        g.stunTimer -= dt;
        return;
    }

    // 輸入：方向鍵 或 滑鼠點擊左/右半屏
    if (IsKeyPressed(KEY_LEFT))
    {
        Shoot(SIDE_LEFT);
    }
    else if (IsKeyPressed(KEY_RIGHT))
    {
        Shoot(SIDE_RIGHT);
    }
    else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        Vector2 m = GetMousePosition();
        Shoot(m.x < GetScreenWidth() / 2.0f ? SIDE_LEFT : SIDE_RIGHT);
    }
}

// ---------------------------------------------------------------------------
// 繪製
// ---------------------------------------------------------------------------

// drawZombie：在 (cx, cy) 畫一隻簡單卡通喪屍
static void DrawZombie(int cx, int cy, bool flash)
{
    Color skin  = flash ? WHITE : (Color){ 106, 168, 79, 255 };   // 綠
    Color cloth = flash ? WHITE : (Color){ 70, 90, 70, 255 };
    float bob = sinf((float)GetTime() * 4.0f) * 4.0f;             // 上下浮動
    cy = (int)(cy + bob);

    // 身體
    DrawRectangle(cx - 28, cy - 5, 56, 80, cloth);
    // 頭
    DrawCircle(cx, cy - 40, 32, skin);
    // 眼睛（紅）
    DrawCircle(cx - 11, cy - 45, 6, RED);
    DrawCircle(cx + 11, cy - 45, 6, RED);
    // 嘴
    DrawRectangle(cx - 10, cy - 28, 20, 5, DARKGREEN);
    // 手臂（往前伸）
    DrawRectangle(cx - 55, cy + 5, 30, 12, skin);
    DrawRectangle(cx + 25, cy + 5, 30, 12, skin);
}

static void Draw(void)
{
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    // 背景：墓地夜色
    ClearBackground((Color){ 22, 34, 22, 255 });
    DrawRectangle(0, sh - 60, sw, 60, (Color){ 35, 50, 35, 255 });   // 地面

    // 中間分隔線
    DrawLine(sw / 2, 60, sw / 2, sh - 60, (Color){ 255, 255, 255, 40 });

    // 分數與時間
    DrawText(TextFormat("Score: %d / %d", g.score, TARGET_SCORE), 20, 60, 24, RAYWHITE);
    DrawText(TextFormat("Time: %.1f", g.timeLeft), sw - 170, 60, 24,
             g.timeLeft < 10.0f ? RED : RAYWHITE);

    // 喪屍
    if (g.visible && !g.won && !g.lost)
    {
        int cx = (g.side == SIDE_LEFT) ? sw / 4 : sw * 3 / 4;
        DrawZombie(cx, sh / 2 + 20, g.hitFlash > 0.0f);
    }

    // 底部操作提示
    DrawText("Click the zombie's side (or use LEFT / RIGHT keys)",
             sw / 2 - MeasureText("Click the zombie's side (or use LEFT / RIGHT keys)", 16) / 2,
             sh - 40, 16, GRAY);

    // 點錯停頓特效
    if (g.missFlash > 0.0f)
    {
        DrawRectangle(0, 0, sw, sh, (Color){ 255, 0, 0, 60 });
    }
    if (g.stunTimer > 0.0f)
    {
        const char *msg = TextFormat("MISS! Stunned %.1fs", g.stunTimer);
        DrawText(msg, sw / 2 - MeasureText(msg, 30) / 2, sh / 2 - 100, 30, RED);
    }

    // 失敗訊息
    if (g.lost)
    {
        DrawRectangle(0, 0, sw, sh, (Color){ 0, 0, 0, 150 });
        const char *msg1 = "TIME UP! You failed...";
        const char *msg2 = "Restarting round...";
        DrawText(msg1, sw / 2 - MeasureText(msg1, 34) / 2, sh / 2 - 40, 34, RED);
        DrawText(msg2, sw / 2 - MeasureText(msg2, 20) / 2, sh / 2 + 10, 20, GRAY);
    }

    // 過關訊息（main 會立刻切到 DONE 畫面，這裡只閃一瞬間）
    if (g.won)
    {
        DrawRectangle(0, 0, sw, sh, (Color){ 0, 80, 0, 180 });
        const char *msg = "YOU WIN!";
        DrawText(msg, sw / 2 - MeasureText(msg, 48) / 2, sh / 2 - 30, 48, YELLOW);
    }
}

static bool IsDone(void) { return g.won; }

static void Shutdown(void)
{
    UnloadSound(sfxHit);
    UnloadSound(sfxMiss);
}

const Game GameZombie = {
    .name = "ShotZombie",
    .init = Init,
    .update = Update,
    .draw = Draw,
    .isDone = IsDone,
    .shutdown = Shutdown,
};
