// 起床鬧鐘挑戰（C + Raylib 桌面版）——主程式與狀態機。
//
// 流程：SETUP（選擇模式 + 設定時間）→ COUNTDOWN（倒數）→ RINGING（響鈴 + 小遊戲）→ DONE（過關）
// 小遊戲由 registry 隨機挑選，過關後鬧鐘自動關閉（機制與骨架相同）。
//
// 兩種設定模式：
//   - 倒計時模式（COUNTDOWN）：設定「時長」，例如 8 小時後響鈴。
//   - 鬧鐘模式（ALARM CLOCK）：設定「目標時間」，連結電腦時間，例如 7:00 響鈴。
//
// 視覺風格：Pixel Night Sky（像素星空風）
//   - 設定/倒數/響鈴：午夜藍星空 + 閃爍星星 + 像素月亮
//   - 起床成功：切換為暖色日出 + 像素太陽
//
// 快速測試（不影響正式 UI）：
//   ./WakeUpAlarmChallenge quick
//   → 跳過設定畫面，直接以 10 秒倒數開始，方便快速測試響鈴與完整流程。
#include "raylib.h"
#include <string.h>
#include <time.h>
#include "alarm.h"
#include "sky.h"
#include "games/game.h"
#include "games/registry.h"

#define SCREEN_W 800
#define SCREEN_H 450

// ---- Pixel Night Sky 調色盤 ----
#define COL_PURPLE   (Color){ 0xB8, 0xA9, 0xE8, 255 }   // 淡紫色（輔助色）
#define COL_STAR     (Color){ 0xFF, 0xE2, 0x9A, 255 }   // 星星黃（強調色）
#define COL_PANEL    (Color){ 0x1C, 0x28, 0x4C, 255 }   // 數字面板（比背景亮一點）
#define COL_BTN      (Color){ 0x2A, 0x38, 0x66, 255 }   // 按鈕底色
#define COL_BTN_HOVER (Color){ 0x3D, 0x4F, 0x8C, 255 }  // 按鈕懸停色
#define COL_DISABLED (Color){ 0x3A, 0x41, 0x5C, 255 }   // 停用按鈕（灰藍）
#define COL_DISABLED_TXT (Color){ 0x77, 0x7E, 0x99, 255 }
// ---- 日出調色盤 ----
#define COL_SUNRISE_TXT (Color){ 0x5A, 0x2E, 0x1A, 255 }  // 深棕文字（亮底好辨識）
#define COL_SUNRISE_BTN (Color){ 0xE8, 0x7A, 0x3C, 255 }  // 日出按鈕橘
#define COL_SUNRISE_BTN_HOVER (Color){ 0xF5, 0x94, 0x55, 255 }

typedef enum {
    STATE_SETUP,      // 設定鬧鐘（時 / 分）
    STATE_COUNTDOWN,  // 倒數中
    STATE_RINGING,    // 響鈴 + 小遊戲進行中
    STATE_DONE,       // 過關完成
} GameState;

// 設定模式：倒計時（時長）或鬧鐘（目標時間，連結電腦時間）。
typedef enum {
    MODE_COUNTDOWN,   // 倒計時模式：設定「時長」，例如 8 小時後響鈴
    MODE_ALARM,       // 鬧鐘模式：設定「目標時間」，例如 7:00 響鈴
} AlarmMode;

// ---------------------------------------------------------------------------
// UI 小工具
// ---------------------------------------------------------------------------

// 畫置中文字（水平居中於視窗）。
static void DrawTextCentered(const char *text, int y, int fontSize, Color color)
{
    int w = MeasureText(text, fontSize);
    DrawText(text, (SCREEN_W - w) / 2, y, fontSize, color);
}

// 畫置中文字（水平居中於指定的 x 座標，用於 HOURS / MINUTES 標籤）。
static void DrawTextCenteredAt(const char *text, int y, int fontSize, Color color, int cx)
{
    int w = MeasureText(text, fontSize);
    DrawText(text, cx - w / 2, y, fontSize, color);
}

// 畫像素風按鈕（只負責繪製，不做任何輸入判定）。
// 滑鼠懸停時變色（hover effect）；enabled=false 時畫成灰色。
// 點擊判定由 ButtonClicked() 在「更新階段」獨立處理（繪製與輸入分離）。
static void DrawButton(Rectangle rect, const char *text, int fontSize,
                       Color base, Color hover, Color textColor, bool enabled)
{
    Vector2 m = GetMousePosition();
    bool hovered = enabled && CheckCollisionPointRec(m, rect);

    DrawRectangleRec(rect, enabled ? (hovered ? hover : base) : COL_DISABLED);
    DrawRectangleLinesEx(rect, 2.0f, enabled ? COL_PURPLE : COL_DISABLED);

    int tw = MeasureText(text, fontSize);
    DrawText(text,
             (int)(rect.x + (rect.width - tw) / 2),
             (int)(rect.y + (rect.height - fontSize) / 2),
             fontSize,
             enabled ? textColor : COL_DISABLED_TXT);
}

// 按鈕點擊判定（更新階段呼叫）：滑鼠「放開」時才算點擊，避免滑鼠移入時誤觸。
// rect 必須與 DrawButton() 使用完全相同的座標；enabled=false 時回傳 false。
static bool ButtonClicked(Rectangle rect, bool enabled)
{
    Vector2 m = GetMousePosition();
    return enabled && CheckCollisionPointRec(m, rect)
        && IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
}

// 畫小時/分鐘的數字面板（置中顯示兩位數）。
static void DrawNumberPanel(Rectangle box, int value)
{
    DrawRectangleRec(box, COL_PANEL);
    DrawRectangleLinesEx(box, 2.0f, COL_PURPLE);
    const char *s = TextFormat("%02d", value);
    int fontSize = 52;
    int tw = MeasureText(s, fontSize);
    DrawText(s,
             (int)(box.x + (box.width - tw) / 2),
             (int)(box.y + (box.height - fontSize) / 2),
             fontSize, COL_STAR);
}

// ---------------------------------------------------------------------------
// 主程式
// ---------------------------------------------------------------------------

int main(int argc, char *argv[])
{
    InitWindow(SCREEN_W, SCREEN_H, "Wake-Up Alarm Challenge");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // ESC 不直接關閉，由狀態機處理

    AlarmInit();
    SkyInit();

    GameState state = STATE_SETUP;
    AlarmMode mode = MODE_COUNTDOWN;   // 預設倒計時模式
    int hours = 8;              // 預設 8 小時
    int minutes = 0;            // 預設 0 分鐘
    const Game *game = NULL;

    // 快速測試模式：./WakeUpAlarmChallenge quick → 直接 10 秒倒數
    bool quick = (argc > 1 && strcmp(argv[1], "quick") == 0);
    if (quick)
    {
        AlarmSet(10);
        state = STATE_COUNTDOWN;
    }

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // -------------------------------------------------------------
        // 更新（輸入判定 + 狀態邏輯）
        switch (state)
        {
        case STATE_SETUP:
        {
            // 模式切換按鈕（倒計時 / 鬧鐘）
            Rectangle modeCountdownBtn = { 240, 78, 140, 40 };
            Rectangle modeAlarmBtn     = { 420, 78, 140, 40 };
            if (ButtonClicked(modeCountdownBtn, true)) mode = MODE_COUNTDOWN;
            if (ButtonClicked(modeAlarmBtn, true))     mode = MODE_ALARM;

            // 滑鼠點擊 +/- 按鈕調整；小時 0～23、分鐘 0～59（不允許負數）
            Rectangle hourMinus   = { 146, 173, 44, 44 };
            Rectangle hourPlus    = { 330, 173, 44, 44 };
            Rectangle minuteMinus = { 426, 173, 44, 44 };
            Rectangle minutePlus  = { 610, 173, 44, 44 };
            Rectangle startBtn    = { 325, 310, 150, 48 };

            if (ButtonClicked(hourMinus, true))
                if (hours > 0) hours--;
            if (ButtonClicked(hourPlus, true))
                if (hours < 23) hours++;
            if (ButtonClicked(minuteMinus, true))
                if (minutes > 0) minutes--;
            if (ButtonClicked(minutePlus, true))
                if (minutes < 59) minutes++;

            // 倒計時模式：0 時 0 分不能開始；鬧鐘模式：任何時間都合法（00:00 也可以）
            bool canStart = (mode == MODE_ALARM) || (hours > 0 || minutes > 0);
            if (ButtonClicked(startBtn, canStart) && canStart)
            {
                if (mode == MODE_COUNTDOWN)
                {
                    AlarmSet(hours * 3600 + minutes * 60);   // 倒計時：時長換算成總秒數
                }
                else
                {
                    // 鬧鐘模式：讀取電腦時間，算出「還差幾秒到目標時間」。
                    // 目標時間今天已過 → 自動算到明天（+24 小時）。
                    time_t now = time(NULL);
                    struct tm *lt = localtime(&now);
                    int nowSec = lt->tm_hour * 3600 + lt->tm_min * 60 + lt->tm_sec;
                    int targetSec = hours * 3600 + minutes * 60;
                    int delta = targetSec - nowSec;
                    if (delta < 0) delta += 24 * 3600;
                    AlarmSet(delta);
                }
                state = STATE_COUNTDOWN;
            }
            break;
        }

        case STATE_COUNTDOWN:
        {
            Rectangle cancelBtn = { 330, 350, 140, 44 };
            if (ButtonClicked(cancelBtn, true))
            {
                AlarmCancel();          // 取消倒數，不響鈴
                state = STATE_SETUP;
            }
            // 倒數結束 → 自動響鈴並隨機進入一款小遊戲
            if (AlarmUpdate())
            {
                game = RegistryPickRandomGame();
                game->init();
                state = STATE_RINGING;
            }
            break;
        }

        case STATE_RINGING:
            AlarmUpdate();          // 維持響鈴（無取消按鈕，只能過關停止）
            game->update(dt);
            if (game->isDone())
            {
                AlarmStop();
                game->shutdown();
                state = STATE_DONE;
            }
            break;

        case STATE_DONE:
        {
            Rectangle homeBtn = { 315, 300, 170, 48 };
            if (ButtonClicked(homeBtn, true))
            {
                state = STATE_SETUP;   // 返回設定畫面，可再玩一次
            }
            break;
        }
        }

        // -------------------------------------------------------------
        // 繪製（背景 → 內容 → 按鈕；按鈕一定畫在最後，確保可見）
        BeginDrawing();

        switch (state)
        {
        case STATE_SETUP:
        {
            DrawNightSky(0.0f);
            DrawTextCentered("WAKE-UP ALARM CHALLENGE", 40, 30, COL_STAR);

            // 模式切換按鈕（與更新階段座標一致）；選中的模式以亮色底 + 黃字標示
            DrawButton((Rectangle){ 240, 78, 140, 40 }, "COUNTDOWN", 16,
                       mode == MODE_COUNTDOWN ? COL_BTN_HOVER : COL_BTN,
                       COL_BTN_HOVER,
                       mode == MODE_COUNTDOWN ? COL_STAR : COL_PURPLE, true);
            DrawButton((Rectangle){ 420, 78, 140, 40 }, "ALARM CLOCK", 16,
                       mode == MODE_ALARM ? COL_BTN_HOVER : COL_BTN,
                       COL_BTN_HOVER,
                       mode == MODE_ALARM ? COL_STAR : COL_PURPLE, true);

            // 副標題依模式變化
            DrawTextCentered(mode == MODE_COUNTDOWN ? "Wake me up in..." : "Wake me up at...",
                             124, 20, COL_PURPLE);

            // 小時面板 + 加減按鈕
            DrawNumberPanel((Rectangle){ 200, 150, 120, 90 }, hours);
            DrawTextCenteredAt("HOURS", 248, 18, COL_PURPLE, 260);
            // 分鐘面板 + 加減按鈕
            DrawNumberPanel((Rectangle){ 480, 150, 120, 90 }, minutes);
            DrawTextCenteredAt("MINUTES", 248, 18, COL_PURPLE, 540);

            // 鬧鐘模式：顯示目前電腦時間，方便設定目標時間
            if (mode == MODE_ALARM)
            {
                time_t now = time(NULL);
                struct tm *lt = localtime(&now);
                DrawTextCentered(TextFormat("NOW: %02d:%02d:%02d",
                                            lt->tm_hour, lt->tm_min, lt->tm_sec),
                                 280, 20, COL_STAR);
            }

            DrawTextCentered(mode == MODE_COUNTDOWN
                                 ? "Set hours and minutes, then press START"
                                 : "Set target time, then press START (past times ring tomorrow)",
                             380, 16, (Color){ 0x8A, 0x90, 0xB0, 255 });

            // 按鈕繪製（與更新階段的座標完全一致）
            DrawButton((Rectangle){ 146, 173, 44, 44 }, "-", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
            DrawButton((Rectangle){ 330, 173, 44, 44 }, "+", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
            DrawButton((Rectangle){ 426, 173, 44, 44 }, "-", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
            DrawButton((Rectangle){ 610, 173, 44, 44 }, "+", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
            bool canStart = (mode == MODE_ALARM) || (hours > 0 || minutes > 0);
            DrawButton((Rectangle){ 325, 310, 150, 48 }, "START", 24, COL_BTN, COL_BTN_HOVER, COL_STAR,
                       canStart);
            break;
        }

        case STATE_COUNTDOWN:
            DrawNightSky(0.6f);   // 更暗，營造深夜等待感
            DrawTextCentered("GOOD NIGHT!", 70, 30, COL_STAR);

            // 大型倒數 HH:MM:SS
            int rem = AlarmRemaining();
            const char *timeStr = TextFormat("%02d:%02d:%02d",
                                             rem / 3600, (rem / 60) % 60, rem % 60);
            DrawTextCentered(timeStr, 140, 72, COL_PURPLE);
            DrawTextCentered("TIME REMAINING", 240, 18, COL_PURPLE);
            DrawTextCentered("Sweet dreams, sleepyhead.", 285, 18,
                             (Color){ 0x8A, 0x90, 0xB0, 255 });

            DrawButton((Rectangle){ 330, 350, 140, 44 }, "CANCEL", 20, COL_BTN, COL_BTN_HOVER, COL_PURPLE, true);
            break;

        case STATE_RINGING:
            game->draw();
            // 頂部提示列：目前遊戲 + 響鈴中（星空風格）
            DrawRectangle(0, 0, SCREEN_W, 40, (Color){ 0x12, 0x1B, 0x36, 200 });
            DrawText(TextFormat("ALARM RINGING - %s", game->name), 10, 10, 20, COL_STAR);
            break;

        case STATE_DONE:
            DrawSunriseSky();
            DrawTextCentered("GOOD MORNING!", 80, 44, COL_SUNRISE_TXT);
            DrawTextCentered("MISSION COMPLETE!", 145, 26, COL_SUNRISE_TXT);
            DrawTextCentered("You survived the morning!", 195, 20,
                             (Color){ 0x7A, 0x45, 0x2A, 255 });

            DrawButton((Rectangle){ 315, 300, 170, 48 }, "BACK HOME", 22,
                       COL_SUNRISE_BTN, COL_SUNRISE_BTN_HOVER,
                       (Color){ 255, 255, 255, 255 }, true);
            break;
        }

        EndDrawing();
    }

    AlarmShutdown();
    CloseWindow();
    return 0;
}