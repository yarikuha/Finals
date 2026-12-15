/*******************************************************************************************
 * memory.c - 小遊戲 1：翻牌配對（C + Raylib 版）
 *
 * ★ 負責組員：【組員 B】（feat/card-flip 分支）
 *
 * 遊戲規則：
 *   - 4x4 盤面共 16 張牌（8 種「顏色 + 字母」組合各兩張），每次開局隨機洗牌
 *   - 滑鼠左鍵點擊翻牌，一次最多翻開兩張
 *   - 圖案相同 → 配對成功，保持翻開（綠色邊框標示）
 *   - 圖案不同 → 停留 0.7 秒後自動蓋回（蓋回期間鎖定點擊防連點）
 *   - 8 對全部配對完成 → 通關（isDone 回傳 true，鬧鐘自動關閉）
 *
 * 整合方式（對齊組長骨架 src/games/game.h 的統一介面）：
 *   - 本檔 export 一個 const Game GameMemory，實作 init/update/draw/isDone/shutdown，
 *     由 registry 隨機挑選、main.c 狀態機於響鈴階段統一驅動。
 *   - update 只處理邏輯、draw 只負責繪製（含 ClearBackground），
 *     版面避開 main.c 頂部 40px 的「ALARM RINGING」提示列。
 *
 * 獨立測試：
 *   - 本檔的 main() 以 #ifdef TEST_MEMORY 包起來：
 *       單獨編譯（-DTEST_MEMORY）→ 產出可試玩的 .exe
 *       與主程式一起編譯（不加巨集）→ 不會 multiple definition of main
 *******************************************************************************************/

#include "memory.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "raylib.h"

/* ===== 盤面與畫面參數（對齊主程式 800x450 視窗）===== */
#define SCREEN_W 800
#define SCREEN_H 450
#define GRID_SIZE 4
#define CARD_COUNT (GRID_SIZE * GRID_SIZE)          /* 16 張牌 */
#define PAIR_COUNT (CARD_COUNT / 2)                 /* 8 對 */
#define CARD_SIZE 72
#define CARD_GAP 8
#define BOARD_X ((SCREEN_W - (GRID_SIZE * CARD_SIZE + (GRID_SIZE - 1) * CARD_GAP)) / 2)
#define BOARD_Y 106                                 /* 避開頂部 40px 提示列 + 標題/進度列 */

/* ===== 遊戲邏輯參數 ===== */
#define MISMATCH_DELAY 0.7f  /* 配對失敗：停留 0.7 秒後蓋回（規範 0.6~0.8 秒） */
#define WIN_DELAY 0.8f       /* 最後一對配對後，延遲讓玩家看到再判定通關 */
#define FLIP_SPEED 6.0f      /* 翻牌動畫速度（每秒 6 個動畫單位） */

/* ===== 配色 ===== */
static const Color BG_COLOR = { 26, 30, 44, 255 };
static const Color TITLE_COLOR = { 255, 211, 105, 255 };
static const Color PROGRESS_COLOR = { 255, 255, 255, 255 };
static const Color HINT_COLOR = { 170, 170, 170, 255 };
static const Color BACK_COLOR = { 58, 63, 85, 255 };
static const Color BACK_TEXT = { 255, 211, 105, 255 };
static const Color FRONT_TEXT = { 26, 30, 44, 255 };
static const Color MATCHED_BORDER = { 123, 237, 159, 255 };
static const Color WIN_COLOR = { 123, 237, 159, 255 };

/* 8 種圖案：字母 + 顏色各異，方便玩家辨識 */
static const char *SYMBOL_LABELS[8] = { "A", "B", "C", "D", "E", "F", "G", "H" };
static const Color SYMBOL_COLORS[8] = {
    { 231, 76, 60, 255 },   /* 紅 */
    { 243, 156, 18, 255 },  /* 橘 */
    { 241, 196, 15, 255 },  /* 黃 */
    { 46, 204, 113, 255 },  /* 綠 */
    { 26, 188, 156, 255 },  /* 青 */
    { 52, 152, 219, 255 },  /* 藍 */
    { 155, 89, 182, 255 },  /* 紫 */
    { 236, 112, 178, 255 }, /* 粉 */
};

/* ===== 內部狀態 ===== */
typedef struct {
    int symbol;   /* 0..7 */
    bool faceUp;  /* 邏輯上已翻開 */
    bool matched; /* 已配對（保持翻開） */
    float anim;   /* 翻牌動畫：0 = 背面、1 = 正面 */
} MemoryCard;

static MemoryCard g_cards[CARD_COUNT];
static int g_flipped[2];    /* 目前翻開中（未配對）的牌索引 */
static int g_flippedCount;  /* 目前翻開數量（0~2） */
static int g_matchedCount;  /* 已配對對數 */
static bool g_locked;       /* 配對失敗蓋回期間鎖定點擊 */
static float g_mismatchTimer;
static float g_winTimer;
static bool g_won;          /* 8 對全配對（開始計時顯示通關畫面） */
static bool g_done;         /* 通關判定成立（isDone 回傳） */
static bool g_inited;       /* 盤面是否已建立 */

/* ===== 內部工具 ===== */

/* 第 index 張牌的盤面矩形 */
static Rectangle CardRect(int index)
{
    int col = index % GRID_SIZE;
    int row = index / GRID_SIZE;
    Rectangle r;
    r.x = (float)(BOARD_X + col * (CARD_SIZE + CARD_GAP));
    r.y = (float)(BOARD_Y + row * (CARD_SIZE + CARD_GAP));
    r.width = (float)CARD_SIZE;
    r.height = (float)CARD_SIZE;
    return r;
}

/* 重置盤面：8 種圖案各兩張、Fisher-Yates 洗牌，回到初始狀態 */
static void ResetBoard(void)
{
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }

    /* 建立牌堆：8 種圖案各兩張 */
    int deck[CARD_COUNT];
    for (int i = 0; i < PAIR_COUNT; i++) {
        deck[2 * i] = i;
        deck[2 * i + 1] = i;
    }

    /* Fisher-Yates 洗牌：每次開局隨機排列 */
    for (int i = CARD_COUNT - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        int tmp = deck[i];
        deck[i] = deck[j];
        deck[j] = tmp;
    }

    for (int i = 0; i < CARD_COUNT; i++) {
        g_cards[i].symbol = deck[i];
        g_cards[i].faceUp = false;
        g_cards[i].matched = false;
        g_cards[i].anim = 0.0f;
    }

    g_flippedCount = 0;
    g_matchedCount = 0;
    g_locked = false;
    g_mismatchTimer = 0.0f;
    g_winTimer = 0.0f;
    g_won = false;
    g_done = false;
    g_inited = true;
}

/* ===== Game 介面實作 ===== */

static void MemoryInit(void)
{
    ResetBoard();
}

static void MemoryUpdate(float dt)
{
    if (!g_inited) ResetBoard();
    if (g_done) return;   /* 已通關：凍結邏輯，等待主程式切換狀態 */

    /* ===== 翻牌動畫：anim 朝目標值移動 ===== */
    for (int i = 0; i < CARD_COUNT; i++) {
        float target = (g_cards[i].faceUp || g_cards[i].matched) ? 1.0f : 0.0f;
        if (g_cards[i].anim < target) {
            g_cards[i].anim += FLIP_SPEED * dt;
            if (g_cards[i].anim > target) g_cards[i].anim = target;
        } else if (g_cards[i].anim > target) {
            g_cards[i].anim -= FLIP_SPEED * dt;
            if (g_cards[i].anim < target) g_cards[i].anim = target;
        }
    }

    /* ===== 配對失敗：倒數蓋回（蓋回期間鎖定點擊） ===== */
    if (g_locked) {
        g_mismatchTimer -= dt;
        if (g_mismatchTimer <= 0.0f) {
            g_cards[g_flipped[0]].faceUp = false;
            g_cards[g_flipped[1]].faceUp = false;
            g_flippedCount = 0;
            g_locked = false;
        }
    }

    /* ===== 滑鼠左鍵翻牌（未鎖定、未通關、未滿兩張時才接受） ===== */
    if (!g_locked && !g_won && g_flippedCount < 2 &&
        IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        Vector2 mouse = GetMousePosition();
        for (int i = 0; i < CARD_COUNT; i++) {
            if (g_cards[i].matched || g_cards[i].faceUp) continue;
            if (!CheckCollisionPointRec(mouse, CardRect(i))) continue;

            g_cards[i].faceUp = true;
            g_flipped[g_flippedCount] = i;
            g_flippedCount++;

            if (g_flippedCount == 2) {
                if (g_cards[g_flipped[0]].symbol == g_cards[g_flipped[1]].symbol) {
                    /* 配對成功：保持翻開 */
                    g_cards[g_flipped[0]].matched = true;
                    g_cards[g_flipped[1]].matched = true;
                    g_matchedCount++;
                    g_flippedCount = 0;
                    if (g_matchedCount >= PAIR_COUNT) {
                        g_won = true;
                        g_winTimer = WIN_DELAY;
                    }
                } else {
                    /* 配對失敗：鎖定點擊，0.7 秒後蓋回 */
                    g_locked = true;
                    g_mismatchTimer = MISMATCH_DELAY;
                }
            }
            break; /* 每幀最多翻一張，避免同一幀誤判兩張 */
        }
    }

    /* ===== 通關判定：最後一對配對後延遲 WIN_DELAY 秒 ===== */
    if (g_won) {
        g_winTimer -= dt;
        if (g_winTimer <= 0.0f) g_done = true;
    }
}

static void MemoryDraw(void)
{
    ClearBackground(BG_COLOR);

    const char *title = "MEMORY MATCH";
    int tw = MeasureText(title, 32);
    DrawText(title, (SCREEN_W - tw) / 2, 44, 32, TITLE_COLOR);

    char progress[48];
    snprintf(progress, sizeof(progress), "Matched: %d / %d", g_matchedCount, PAIR_COUNT);
    int pw = MeasureText(progress, 20);
    DrawText(progress, (SCREEN_W - pw) / 2, 80, 20, PROGRESS_COLOR);

    for (int i = 0; i < CARD_COUNT; i++) {
        const MemoryCard *card = &g_cards[i];
        Rectangle r = CardRect(i);

        /* 翻牌動畫：水平縮放模擬翻轉，anim 跨過 0.5 時切換正/背面 */
        float sx = fabsf(1.0f - 2.0f * card->anim);
        if (sx < 0.02f) continue; /* 側面邊緣，不繪製 */

        Rectangle d;
        d.x = r.x + (r.width - r.width * sx) * 0.5f;
        d.y = r.y;
        d.width = r.width * sx;
        d.height = r.height;

        bool showFront = card->anim >= 0.5f;
        Color bg = showFront ? SYMBOL_COLORS[card->symbol] : BACK_COLOR;
        DrawRectangleRounded(d, 0.12f, 12, bg);
        if (card->matched) {
            DrawRectangleRoundedLinesEx(d, 0.12f, 12, 2.0f, MATCHED_BORDER);
        }

        if (sx > 0.6f) { /* 夠寬才畫文字，避免擠成一條 */
            const char *label = showFront ? SYMBOL_LABELS[card->symbol] : "?";
            int fontSize = showFront ? 30 : 26;
            int lw = MeasureText(label, fontSize);
            Color fg = showFront ? FRONT_TEXT : BACK_TEXT;
            DrawText(label,
                     (int)(d.x + (d.width - lw) * 0.5f),
                     (int)(d.y + (d.height - fontSize) * 0.5f),
                     fontSize, fg);
        }
    }

    const char *hint = "Click cards to flip. Match all 8 pairs to win!";
    int hw = MeasureText(hint, 16);
    DrawText(hint, (SCREEN_W - hw) / 2, SCREEN_H - 26, 16, HINT_COLOR);

    if (g_won) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 0, 0, 0, 160 });
        const char *msg = "YOU WIN!";
        int mw = MeasureText(msg, 48);
        DrawText(msg, (SCREEN_W - mw) / 2, SCREEN_H / 2 - 60, 48, WIN_COLOR);
        const char *sub = "All 8 pairs matched!";
        int sw = MeasureText(sub, 20);
        DrawText(sub, (SCREEN_W - sw) / 2, SCREEN_H / 2 + 10, 20, RAYWHITE);
    }
}

static bool MemoryIsDone(void)
{
    return g_done;
}

static void MemoryShutdown(void)
{
    g_inited = false;   /* 重置標記，下次 init 會重新建盤 */
}

/* ===== 統一介面實例（供 registry / main.c 驅動）===== */
const Game GameMemory = {
    .name = "Memory Match",
    .init = MemoryInit,
    .update = MemoryUpdate,
    .draw = MemoryDraw,
    .isDone = MemoryIsDone,
    .shutdown = MemoryShutdown,
};

/* ===== 獨立試玩入口 ===== */
int PlayMemoryGame(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "Memory Match - Card Flip");
    SetTargetFPS(60);
    MemoryInit();

    int result = 1;
    bool finished = false;
    float finishTimer = 0.0f;

    while (!WindowShouldClose()) {
        BeginDrawing();

        if (!finished) {
            MemoryUpdate(GetFrameTime());
            MemoryDraw();
            if (MemoryIsDone()) {
                finished = true;
                result = 0;
            }
        } else {
            /* 通關畫面：按 ENTER / SPACE 或等 3 秒自動關閉 */
            MemoryDraw();
            const char *tip = "Press ENTER / SPACE or wait 3s to exit";
            int ew = MeasureText(tip, 16);
            DrawText(tip, (SCREEN_W - ew) / 2, SCREEN_H / 2 + 60, 16, HINT_COLOR);

            finishTimer += GetFrameTime();
            if (finishTimer >= 3.0f ||
                IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
                EndDrawing();
                break;
            }
        }

        EndDrawing();
    }

    CloseWindow();
    return result;
}

/* ===== 獨立測試入口 =====
 * 只有定義 TEST_MEMORY 時才編入 main()，
 * 避免與主程式的 main() 產生 multiple definition 衝突。
 * 編譯範例：
 *   gcc -DTEST_MEMORY ... -o memory_test.exe
 */
#ifdef TEST_MEMORY
int main(void)
{
    return PlayMemoryGame();
}
#endif
