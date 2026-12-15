/*******************************************************************************************
 * game256.c - 小遊戲 2：256 醒腦小遊戲（簡化版 2048，C + Raylib 版）
 *
 * ★ 負責組員：【Yun】（feat/game-256 分支）
 *
 * 遊戲規則：
 *   - 4x4 盤面，開局隨機放置兩顆「2」
 *   - 方向鍵 ↑↓←→ 或 W A S D 將所有牌往該方向移動
 *   - 相同數字的牌碰撞會合併（每次移動每張牌最多合併一次）
 *   - 每次有效移動後，隨機空格生成新牌：2（90%）或 4（10%）
 *   - 任一數字達 256 → 過關（isDone 回傳 true，鬧鐘自動關閉）
 *   - 盤面滿且無任何方向可合併 → 顯示 "NO MOVES! RESETTING..." 後自動重置
 *
 * 整合方式（對齊組長骨架 src/games/game.h 的統一介面）：
 *   - 本檔 export 一個 const Game Game256，實作 init/update/draw/isDone/shutdown，
 *     由 registry 隨機挑選、main.c 狀態機於響鈴階段統一驅動。
 *   - update 只處理邏輯、draw 只負責繪製（含 ClearBackground），
 *     版面避開 main.c 頂部 40px 的「ALARM RINGING」提示列。
 *
 * 獨立測試：
 *   - 本檔的 main() 以 #ifdef TEST_256 包起來：
 *       單獨編譯（-DTEST_256）→ 產出可試玩的 .exe
 *       與主程式一起編譯（不加巨集）→ 不會 multiple definition of main
 *******************************************************************************************/

#include "games/game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "raylib.h"

/* ===== 盤面與畫面參數（對齊主程式 800x450 視窗）===== */
#define SCREEN_W 800
#define SCREEN_H 450
#define GRID_SIZE 4
#define CELL_SIZE 72
#define CELL_GAP 8
#define BOARD_W (GRID_SIZE * CELL_SIZE + (GRID_SIZE - 1) * CELL_GAP)
#define BOARD_X ((SCREEN_W - BOARD_W) / 2)
#define BOARD_Y 100   /* 避開頂部 40px 提示列 + 標題列 */

/* ===== 遊戲邏輯參數 ===== */
#define WIN_VALUE 256        /* 過關條件：任一數字達 256 */
#define WIN_DELAY 0.8f       /* 達 256 後延遲，讓玩家看到再判定過關 */
#define RESET_DELAY 1.2f     /* 死局：顯示提示後自動重置的延遲 */
#define SPAWN_FOUR_CHANCE 10 /* 新牌有 10% 機率是 4，其餘為 2 */

/* ===== 配色 ===== */
static const Color BG_COLOR = { 26, 30, 44, 255 };
static const Color TITLE_COLOR = { 255, 211, 105, 255 };
static const Color HINT_COLOR = { 170, 170, 170, 255 };
static const Color EMPTY_COLOR = { 58, 63, 85, 255 };
static const Color DARK_TEXT = { 26, 30, 44, 255 };
static const Color LIGHT_TEXT = { 255, 255, 255, 255 };
static const Color WIN_COLOR = { 123, 237, 159, 255 };
static const Color STUCK_COLOR = { 231, 76, 60, 255 };

/* 2~256 的磚塊顏色（索引 = log2(值)，0 保留不使用） */
static const Color TILE_COLORS[9] = {
    { 0, 0, 0, 0 },
    { 238, 228, 218, 255 },  /* 2   */
    { 237, 224, 200, 255 },  /* 4   */
    { 242, 177, 121, 255 },  /* 8   */
    { 245, 149, 99, 255 },   /* 16  */
    { 246, 124, 95, 255 },   /* 32  */
    { 246, 94, 59, 255 },    /* 64  */
    { 237, 207, 114, 255 },  /* 128 */
    { 245, 166, 35, 255 },   /* 256 */
};

/* ===== 移動方向 ===== */
#define DIR_LEFT 0
#define DIR_RIGHT 1
#define DIR_UP 2
#define DIR_DOWN 3

/* ===== 內部狀態 ===== */
static int g_board[GRID_SIZE * GRID_SIZE]; /* 0 = 空格，其餘為磚塊數值 */
static bool g_won;          /* 已達 256（凍結輸入，計時中） */
static bool g_done;         /* 過關判定成立（isDone 回傳） */
static bool g_stuck;        /* 死局提示中（計時自動重置） */
static float g_winTimer;
static float g_stuckTimer;
static bool g_inited;       /* 盤面是否已建立 */

/* ===== 內部工具 ===== */

/* 第 (row, col) 格的盤面矩形 */
static Rectangle CellRect(int row, int col)
{
    Rectangle r;
    r.x = (float)(BOARD_X + col * (CELL_SIZE + CELL_GAP));
    r.y = (float)(BOARD_Y + row * (CELL_SIZE + CELL_GAP));
    r.width = (float)CELL_SIZE;
    r.height = (float)CELL_SIZE;
    return r;
}

/* 數值 → 顏色索引（log2），超出範圍回傳 0 */
static int ValueColorIndex(int value)
{
    int idx = 0;
    while (value > 1 && idx < 8) {
        value >>= 1;
        idx++;
    }
    return idx;
}

/* 將一行/列（line 依移動方向排列）滑動並合併，回傳內容是否改變。
 * 每張牌每次移動最多合併一次：合併後跳過該磚，不與下一顆再合併。 */
static bool SlideLine(int *line, int len)
{
    int before[4];
    memcpy(before, line, (size_t)len * sizeof(int));

    int tmp[4];
    int count = 0;
    for (int i = 0; i < len; i++) {
        if (line[i] != 0) tmp[count++] = line[i];
    }
    for (int i = 0; i < count - 1; i++) {
        if (tmp[i] == tmp[i + 1]) {
            tmp[i] *= 2; /* 合併：此磚已用掉本次移動的合併機會 */
            for (int j = i + 1; j < count - 1; j++) tmp[j] = tmp[j + 1];
            count--;
        }
    }
    for (int i = 0; i < len; i++) line[i] = (i < count) ? tmp[i] : 0;

    return memcmp(before, line, (size_t)len * sizeof(int)) != 0;
}

/* 執行一次移動：回傳盤面是否改變（未改變 = 該方向無效） */
static bool ApplyMove(int dir)
{
    /* 建立遍歷索引：每條線依移動方向排列 */
    int idx[GRID_SIZE * GRID_SIZE];
    for (int i = 0; i < GRID_SIZE; i++) {
        for (int j = 0; j < GRID_SIZE; j++) {
            int row, col;
            switch (dir) {
                case DIR_LEFT:  row = i; col = j; break;
                case DIR_RIGHT: row = i; col = GRID_SIZE - 1 - j; break;
                case DIR_UP:    row = j; col = i; break;
                default:        row = GRID_SIZE - 1 - j; col = i; break; /* DIR_DOWN */
            }
            idx[i * GRID_SIZE + j] = row * GRID_SIZE + col;
        }
    }

    bool moved = false;
    for (int i = 0; i < GRID_SIZE; i++) {
        int line[GRID_SIZE];
        for (int j = 0; j < GRID_SIZE; j++) line[j] = g_board[idx[i * GRID_SIZE + j]];
        if (SlideLine(line, GRID_SIZE)) {
            moved = true;
            for (int j = 0; j < GRID_SIZE; j++) g_board[idx[i * GRID_SIZE + j]] = line[j];
        }
    }
    return moved;
}

/* 隨機空格生成新磚：2（90%）或 4（10%） */
static void SpawnTile(void)
{
    int empty[GRID_SIZE * GRID_SIZE];
    int count = 0;
    for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
        if (g_board[i] == 0) empty[count++] = i;
    }
    if (count == 0) return;

    int cell = empty[rand() % count];
    g_board[cell] = (rand() % 100 < SPAWN_FOUR_CHANCE) ? 4 : 2;
}

/* 死局檢查：盤面已滿，且任何方向都沒有相同數字的相鄰磚 */
static bool IsStuck(void)
{
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {
            int v = g_board[row * GRID_SIZE + col];
            if (v == 0) return false; /* 還有空格：不視為死局 */
            if (col + 1 < GRID_SIZE && g_board[row * GRID_SIZE + col + 1] == v) return false;
            if (row + 1 < GRID_SIZE && g_board[(row + 1) * GRID_SIZE + col] == v) return false;
        }
    }
    return true;
}

/* 是否已有磚塊達過關數值 */
static bool HasWon(void)
{
    for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
        if (g_board[i] >= WIN_VALUE) return true;
    }
    return false;
}

/* 重置盤面：清空後隨機放置兩顆「2」 */
static void ResetBoard(void)
{
    static bool seeded = false;
    if (!seeded) {
        srand((unsigned int)time(NULL));
        seeded = true;
    }

    memset(g_board, 0, sizeof(g_board));
    g_won = false;
    g_done = false;
    g_stuck = false;
    g_winTimer = 0.0f;
    g_stuckTimer = 0.0f;

    /* 開局兩顆初始磚：固定為 2，隨機空格放置 */
    for (int n = 0; n < 2; n++) {
        int empty[GRID_SIZE * GRID_SIZE];
        int count = 0;
        for (int i = 0; i < GRID_SIZE * GRID_SIZE; i++) {
            if (g_board[i] == 0) empty[count++] = i;
        }
        g_board[empty[rand() % count]] = 2;
    }
    g_inited = true;
}

/* ===== Game 介面實作 ===== */

static void Game256Init(void)
{
    ResetBoard();
}

static void Game256Update(float dt)
{
    if (!g_inited) ResetBoard();
    if (g_done) return; /* 已過關：凍結邏輯，等待主程式切換狀態 */

    /* ===== 死局提示倒數：時間到自動重置盤面 ===== */
    if (g_stuck) {
        g_stuckTimer -= dt;
        if (g_stuckTimer <= 0.0f) ResetBoard();
        return;
    }

    /* ===== 過關倒數：延遲 WIN_DELAY 秒讓玩家看到 256 ===== */
    if (g_won) {
        g_winTimer -= dt;
        if (g_winTimer <= 0.0f) g_done = true;
        return;
    }

    /* ===== 按鍵輸入：方向鍵或 WASD，每幀最多移動一次 ===== */
    int dir = -1;
    if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)) dir = DIR_LEFT;
    else if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)) dir = DIR_RIGHT;
    else if (IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)) dir = DIR_UP;
    else if (IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)) dir = DIR_DOWN;

    if (dir < 0) return;
    if (!ApplyMove(dir)) return; /* 該方向無效：盤面未變，不生成新磚 */

    /* ===== 過關判定：達 256 → 凍結輸入，計時後判定通關 ===== */
    if (HasWon()) {
        g_won = true;
        g_winTimer = WIN_DELAY;
        return;
    }

    /* ===== 有效移動：生成新磚，再檢查死局 ===== */
    SpawnTile();
    if (IsStuck()) {
        g_stuck = true;
        g_stuckTimer = RESET_DELAY;
    }
}

static void Game256Draw(void)
{
    ClearBackground(BG_COLOR);

    const char *title = "256";
    int tw = MeasureText(title, 36);
    DrawText(title, (SCREEN_W - tw) / 2, 46, 36, TITLE_COLOR);

    /* ===== 4x4 盤面與磚塊 ===== */
    for (int row = 0; row < GRID_SIZE; row++) {
        for (int col = 0; col < GRID_SIZE; col++) {
            Rectangle r = CellRect(row, col);
            int value = g_board[row * GRID_SIZE + col];
            DrawRectangleRounded(r, 0.12f, 12, EMPTY_COLOR);
            if (value == 0) continue;

            int idx = ValueColorIndex(value);
            DrawRectangleRounded(r, 0.12f, 12, TILE_COLORS[idx]);

            char label[16];
            snprintf(label, sizeof(label), "%d", value);
            int fontSize = (value >= 128) ? 24 : 30;
            int lw = MeasureText(label, fontSize);
            Color fg = (value <= 4) ? DARK_TEXT : LIGHT_TEXT;
            DrawText(label,
                     (int)(r.x + (r.width - lw) * 0.5f),
                     (int)(r.y + (r.height - fontSize) * 0.5f),
                     fontSize, fg);
        }
    }

    const char *hint = "Arrow keys / W A S D to move - Merge tiles to 256!";
    int hw = MeasureText(hint, 16);
    DrawText(hint, (SCREEN_W - hw) / 2, SCREEN_H - 26, 16, HINT_COLOR);

    /* ===== 死局提示 ===== */
    if (g_stuck) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 0, 0, 0, 160 });
        const char *msg = "NO MOVES! RESETTING...";
        int mw = MeasureText(msg, 32);
        DrawText(msg, (SCREEN_W - mw) / 2, SCREEN_H / 2 - 30, 32, STUCK_COLOR);
    }

    /* ===== 過關畫面 ===== */
    if (g_won) {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, (Color){ 0, 0, 0, 160 });
        const char *msg = "YOU WIN!";
        int mw = MeasureText(msg, 48);
        DrawText(msg, (SCREEN_W - mw) / 2, SCREEN_H / 2 - 60, 48, WIN_COLOR);
        const char *sub = "You reached 256!";
        int sw = MeasureText(sub, 20);
        DrawText(sub, (SCREEN_W - sw) / 2, SCREEN_H / 2 + 10, 20, RAYWHITE);
    }
}

static bool Game256IsDone(void)
{
    return g_done;
}

static void Game256Shutdown(void)
{
    g_inited = false; /* 重置標記，下次 init 會重新建盤 */
}

/* ===== 統一介面實例（供 registry / main.c 驅動）===== */
const Game Game256 = {
    .name = "256",
    .init = Game256Init,
    .update = Game256Update,
    .draw = Game256Draw,
    .isDone = Game256IsDone,
    .shutdown = Game256Shutdown,
};

/* ===== 獨立試玩入口 ===== */
int PlayGame256(void)
{
    InitWindow(SCREEN_W, SCREEN_H, "256 - Simplified Puzzle");
    SetTargetFPS(60);
    Game256Init();

    int result = 1;
    bool finished = false;
    float finishTimer = 0.0f;

    while (!WindowShouldClose()) {
        BeginDrawing();

        if (!finished) {
            Game256Update(GetFrameTime());
            Game256Draw();
            if (Game256IsDone()) {
                finished = true;
                result = 0;
            }
        } else {
            /* 過關畫面：按 ENTER / SPACE 或等 3 秒自動關閉 */
            Game256Draw();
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
 * 只有定義 TEST_256 時才編入 main()，
 * 避免與主程式的 main() 產生 multiple definition 衝突。
 * 編譯範例：
 *   gcc -DTEST_256 ... -o game256_test.exe
 */
#ifdef TEST_256
int main(void)
{
    return PlayGame256();
}
#endif