// 起床鬧鐘挑戰（C + Raylib 桌面版）——主程式與狀態機。
//
// 流程：SETUP（選擇模式 + 設定時間）→ COUNTDOWN（倒數）→ RINGING（響鈴 + 小遊戲）→ DONE（過關）
// 小遊戲由 registry 隨機挑選，過關後鬧鐘自動關閉（機制與骨架相同）。
//
// 兩種設定模式：
//   - 倒計時模式（COUNTDOWN）：設定「時長」，例如 8 小時後響鈴。
//   - 鬧鐘模式（ALARM CLOCK）：滾動時間軸設定「目標時間」，連結電腦時間，例如 7:00 響鈴。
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

// 畫滾動時間軸（鬧鐘模式專用）：中央為選取值，上下顯示相鄰值並漸淡。
// max = 值總數（小時 24 / 分鐘 60），spacing = 每列垂直間距（像素）。
// active = 是否為鍵盤操控的選取輪（選取中邊框為黃色）。
static void DrawTimeWheel(Rectangle box, int value, int max, int fontSize, int spacing, bool active)
{
    DrawRectangleRec(box, COL_PANEL);
    DrawRectangleLinesEx(box, 2.0f, active ? COL_STAR : COL_PURPLE);

    // 中央選取帶（高亮）
    Rectangle band = { box.x + 2.0f, box.y + box.height / 2.0f - spacing / 2.0f,
                       box.width - 4.0f, (float)spacing };
    DrawRectangleRec(band, COL_BTN_HOVER);
    DrawRectangleLinesEx(band, 1.0f, COL_STAR);

    // 畫 5 列數字：中央為選取值（亮黃），上下逐漸變淡
    for (int i = -2; i <= 2; i++)
    {
        int v = ((value + i) % max + max) % max;
        int cy = (int)(box.y + box.height / 2.0f + i * spacing);
        int d = (i < 0) ? -i : i;
        Color col = (i == 0)
                  ? COL_STAR
                  : (Color){ 0x8A, 0x90, 0xB0, (unsigned char)(170 - d * 70) };
        DrawTextCenteredAt(TextFormat("%02d", v), cy - fontSize / 2, fontSize, col,
                           (int)(box.x + box.width / 2.0f));
    }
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

    // 鬧鐘模式滾輪拖曳狀態
    int   draggingWheel = -1;    // -1=未拖曳, 0=小時輪, 1=分鐘輪
    float dragStartY    = 0.0f;  // 拖曳起始 Y 座標
    int   dragStartVal  = 0;     // 拖曳起始時的值
    int   selectedWheel = 0;     // 鍵盤操控的選取輪：0=小時輪, 1=分鐘輪
    float wheelCooldown = 0.0f;  // 滾輪冷卻秒數：避免觸控面板一次滑動跳太多格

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
            if (ButtonClicked(modeAlarmBtn, true))
            {
                mode = MODE_ALARM;
                // 預設帶入目前電腦時間，再捲動調整（直覺起點）
                time_t now = time(NULL);
                struct tm *lt = localtime(&now);
                hours = lt->tm_hour;
                minutes = lt->tm_min;
            }

            if (mode == MODE_COUNTDOWN)
            {
                // 倒計時模式：滑鼠點擊 +/- 按鈕調整；小時 0～23、分鐘 0～59（不允許負數）
                Rectangle hourMinus   = { 146, 173, 44, 44 };
                Rectangle hourPlus    = { 330, 173, 44, 44 };
                Rectangle minuteMinus = { 426, 173, 44, 44 };
                Rectangle minutePlus  = { 610, 173, 44, 44 };

                if (ButtonClicked(hourMinus, true))
                    if (hours > 0) hours--;
                if (ButtonClicked(hourPlus, true))
                    if (hours < 23) hours++;
                if (ButtonClicked(minuteMinus, true))
                    if (minutes > 0) minutes--;
                if (ButtonClicked(minutePlus, true))
                    if (minutes < 59) minutes++;
            }
            else
            {
                // 鬧鐘模式：滾動時間軸（拖曳／滾輪／鍵盤調整，數值環繞 0～23 / 0～59）
                Rectangle hourWheel   = { 295, 154, 90, 160 };
                Rectangle minuteWheel = { 415, 154, 90, 160 };
                Vector2 m = GetMousePosition();
                float wheelStep = GetMouseWheelMove();

                // 滾輪冷卻：每次調整後 0.15 秒內不接受新的滾輪事件，
                // 且單次事件最多 1 格（觸控面板滑動會產生大量連續事件，
                // 不限制會一次跳好幾格）
                if (wheelCooldown > 0.0f) wheelCooldown -= dt;
                if (wheelStep != 0.0f && wheelCooldown <= 0.0f)
                {
                    int dir = (wheelStep > 0) ? 1 : -1;
                    if (CheckCollisionPointRec(m, hourWheel))
                        hours = (hours + dir + 24) % 24;
                    if (CheckCollisionPointRec(m, minuteWheel))
                        minutes = (minutes + dir + 60) % 60;
                    wheelCooldown = 0.15f;
                }

                // 拖曳：按住輪內並上下移動，每 500px 換一格（正常手感）
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                {
                    if (CheckCollisionPointRec(m, hourWheel))
                    { draggingWheel = 0; dragStartY = m.y; dragStartVal = hours; selectedWheel = 0; }
                    else if (CheckCollisionPointRec(m, minuteWheel))
                    { draggingWheel = 1; dragStartY = m.y; dragStartVal = minutes; selectedWheel = 1; }
                }
                if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) && draggingWheel >= 0)
                {
                    float delta = (dragStartY - m.y) / 500.0f;
                    int step = (int)(delta + (delta > 0 ? 0.5f : -0.5f));
                    int max = (draggingWheel == 0) ? 24 : 60;
                    int v = ((dragStartVal + step) % max + max) % max;
                    if (draggingWheel == 0) hours = v;
                    else                    minutes = v;
                }
                if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) draggingWheel = -1;

                // 鍵盤操控：左右鍵切換小時／分鐘輪，上下鍵調整選取輪（1 格）
                if (IsKeyPressed(KEY_LEFT)  || IsKeyPressed(KEY_RIGHT))
                    selectedWheel = 1 - selectedWheel;
                if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_DOWN))
                {
                    int dir = IsKeyPressed(KEY_UP) ? 1 : -1;
                    if (selectedWheel == 0)
                        hours = (hours + dir + 24) % 24;
                    else
                        minutes = (minutes + dir + 60) % 60;
                }
            }

            // 倒計時模式：0 時 0 分不能開始；鬧鐘模式：任何時間都合法（00:00 也可以）
            // START 位置依模式不同：倒計時在面板下方，鬧鐘在滾輪下方
            Rectangle startBtn = (mode == MODE_ALARM)
                               ? (Rectangle){ 325, 336, 150, 44 }
                               : (Rectangle){ 325, 310, 150, 48 };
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

            bool canStart = (mode == MODE_ALARM) || (hours > 0 || minutes > 0);

            if (mode == MODE_COUNTDOWN)
            {
                // ---- 倒計時模式：數字面板 + +/- 按鈕（原有版面） ----
                DrawTextCentered("Wake me up in...", 124, 20, COL_PURPLE);

                DrawNumberPanel((Rectangle){ 200, 150, 120, 90 }, hours);
                DrawTextCenteredAt("HOURS", 248, 18, COL_PURPLE, 260);
                DrawNumberPanel((Rectangle){ 480, 150, 120, 90 }, minutes);
                DrawTextCenteredAt("MINUTES", 248, 18, COL_PURPLE, 540);

                DrawTextCentered("Set hours and minutes, then press START",
                                 380, 16, (Color){ 0x8A, 0x90, 0xB0, 255 });
            }
            else
            {
                // ---- 鬧鐘模式：滾動時間軸（wake me up at __:__） ----
                DrawTextCentered("wake me up at", 120, 22, COL_PURPLE);

                // 小時輪 + 冒號 + 分鐘輪（與更新階段座標一致）；鍵盤選取輪以黃框標示
                DrawTimeWheel((Rectangle){ 295, 154, 90, 160 }, hours, 24, 40, 30, selectedWheel == 0);
                DrawText(":", 393, 212, 44, COL_STAR);
                DrawTimeWheel((Rectangle){ 415, 154, 90, 160 }, minutes, 60, 40, 30, selectedWheel == 1);

                DrawTextCenteredAt("HOURS", 320, 14, COL_PURPLE, 340);
                DrawTextCenteredAt("MINUTES", 320, 14, COL_PURPLE, 460);

                // 右側顯示目前電腦時間（放在月亮下方，避免重疊）
                time_t now = time(NULL);
                struct tm *lt = localtime(&now);
                const char *nowTxt = TextFormat("NOW: %02d:%02d:%02d",
                                                lt->tm_hour, lt->tm_min, lt->tm_sec);
                DrawText(nowTxt, SCREEN_W - MeasureText(nowTxt, 20) - 20, 124, 20, COL_STAR);

                DrawTextCentered("arrows: left/right switch wheel, up/down adjust (past times ring tomorrow)",
                                 398, 14, (Color){ 0x8A, 0x90, 0xB0, 255 });
            }

            if (mode == MODE_COUNTDOWN)
            {
                // 倒計時模式按鈕（與更新階段座標完全一致）
                DrawButton((Rectangle){ 146, 173, 44, 44 }, "-", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
                DrawButton((Rectangle){ 330, 173, 44, 44 }, "+", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
                DrawButton((Rectangle){ 426, 173, 44, 44 }, "-", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
                DrawButton((Rectangle){ 610, 173, 44, 44 }, "+", 24, COL_BTN, COL_BTN_HOVER, COL_STAR, true);
                DrawButton((Rectangle){ 325, 310, 150, 48 }, "START", 24, COL_BTN, COL_BTN_HOVER, COL_STAR,
                           canStart);
            }
            else
            {
                // 鬧鐘模式：START 在滾輪下方
                DrawButton((Rectangle){ 325, 336, 150, 44 }, "START", 22, COL_BTN, COL_BTN_HOVER, COL_STAR,
                           canStart);
            }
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