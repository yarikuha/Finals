// 256 簡化版（組長負責）——目前為骨架樁，按 Enter 即過關。
#include "games/game.h"
#include "raylib.h"

static bool done = false;

static void Init(void)  { done = false; }
static void Update(float dt) { (void)dt; if (IsKeyPressed(KEY_ENTER)) done = true; }
static void Draw(void)
{
    ClearBackground((Color){ 60, 40, 20, 255 });
    DrawText("256 (stub)", 40, 80, 28, RAYWHITE);
    DrawText("Press ENTER to complete (stub)", 40, 130, 18, GRAY);
}
static bool IsDone(void) { return done; }
static void Shutdown(void) { }

const Game Game256 = {
    .name = "256",
    .init = Init,
    .update = Update,
    .draw = Draw,
    .isDone = IsDone,
    .shutdown = Shutdown,
};
