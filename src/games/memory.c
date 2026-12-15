// 翻牌配對（組員 A 負責）——目前為骨架樁，按 Enter 即過關。
#include "games/game.h"
#include "raylib.h"

static bool done = false;

static void Init(void)  { done = false; }
static void Update(float dt) { (void)dt; if (IsKeyPressed(KEY_ENTER)) done = true; }
static void Draw(void)
{
    ClearBackground((Color){ 30, 30, 60, 255 });
    DrawText("Memory Match (stub)", 40, 80, 28, RAYWHITE);
    DrawText("Press ENTER to complete (stub)", 40, 130, 18, GRAY);
}
static bool IsDone(void) { return done; }
static void Shutdown(void) { }

const Game GameMemory = {
    .name = "Memory Match",
    .init = Init,
    .update = Update,
    .draw = Draw,
    .isDone = IsDone,
    .shutdown = Shutdown,
};
