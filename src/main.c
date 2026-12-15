// 起床鬧鐘挑戰（C + Raylib 桌面版）——主程式與狀態機。
//
// 流程：SETUP（設定時間）→ COUNTDOWN（倒數）→ RINGING（響鈴 + 小遊戲）→ DONE（過關）
// 小遊戲由 registry 隨機挑選，過關後鬧鐘自動關閉。
#include "raylib.h"
#include <stddef.h>
#include "alarm.h"
#include "games/game.h"
#include "games/registry.h"

#define SCREEN_W 800
#define SCREEN_H 450

typedef enum {
    STATE_SETUP,      // 設定鬧鐘時間
    STATE_COUNTDOWN,  // 倒數中
    STATE_RINGING,    // 響鈴 + 小遊戲進行中
    STATE_DONE,       // 過關完成
} GameState;

int main(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "Wake-Up Alarm Challenge");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);   // ESC 不直接關閉，由狀態機處理

    AlarmInit();

    GameState state = STATE_SETUP;
    int    countdown = 10;          // 骨架階段：以「秒」為單位，上下鍵調整
    const Game *game = NULL;

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();

        // -------------------------------------------------------------
        switch (state)
        {
        case STATE_SETUP:
            // 上下鍵調整秒數（1～600），Enter 開始
            if (IsKeyPressed(KEY_UP))   countdown++;
            if (IsKeyPressed(KEY_DOWN)) countdown--;
            if (countdown < 1)   countdown = 1;
            if (countdown > 600) countdown = 600;
            if (IsKeyPressed(KEY_ENTER))
            {
                AlarmSet(countdown);
                state = STATE_COUNTDOWN;
            }
            break;

        case STATE_COUNTDOWN:
            if (AlarmUpdate(dt))
            {
                // 時間到：隨機挑一個小遊戲並進入
                game = RegistryPickRandomGame();
                game->init();
                state = STATE_RINGING;
            }
            break;

        case STATE_RINGING:
            AlarmUpdate(dt);        // 維持響鈴
            game->update(dt);
            if (game->isDone())
            {
                AlarmStop();
                game->shutdown();
                state = STATE_DONE;
            }
            break;

        case STATE_DONE:
            if (IsKeyPressed(KEY_ENTER)) state = STATE_SETUP;   // 再玩一次
            break;
        }

        // -------------------------------------------------------------
        // 繪製
        BeginDrawing();

        switch (state)
        {
        case STATE_SETUP:
            ClearBackground(RAYWHITE);
            DrawText("Wake-Up Alarm Challenge", 180, 60, 30, DARKBLUE);
            DrawText("Set alarm with UP / DOWN (seconds)", 180, 140, 20, DARKGRAY);
            DrawText(TextFormat("%d sec", countdown), 340, 200, 48, MAROON);
            DrawText("Press ENTER to start", 290, 300, 20, DARKGREEN);
            break;

        case STATE_COUNTDOWN:
            ClearBackground((Color){ 20, 24, 40, 255 });
            DrawText("Counting down...", 280, 120, 26, GRAY);
            DrawText(TextFormat("%d", AlarmRemaining()), 350, 180, 80, RAYWHITE);
            DrawText("seconds", 360, 280, 20, GRAY);
            break;

        case STATE_RINGING:
            game->draw();
            // 頂部提示列：目前遊戲 + 響鈴中
            DrawRectangle(0, 0, SCREEN_W, 40, (Color){ 0, 0, 0, 160 });
            DrawText(TextFormat("ALARM RINGING - %s", game->name), 10, 10, 20, YELLOW);
            break;

        case STATE_DONE:
            ClearBackground((Color){ 20, 60, 30, 255 });
            DrawText("Alarm cleared! You're awake!", 160, 160, 30, RAYWHITE);
            DrawText("Press ENTER to set a new alarm", 220, 240, 20, GRAY);
            break;
        }

        EndDrawing();
    }

    AlarmShutdown();
    CloseWindow();
    return 0;
}
