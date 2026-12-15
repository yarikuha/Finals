// ShotZombie 喪屍射擊（組員 B 負責）——目前為骨架樁，按 Enter 即過關。
#include "games/game.h"
#include "raylib.h"

static bool done = false;

static void Init(void)  { done = false; }
static void Update(float dt) { (void)dt; if (IsKeyPressed(KEY_ENTER)) done = true; }
static void Draw(void)
{
    ClearBackground((Color){ 20, 50, 20, 255 });
    DrawText("ShotZombie (stub)", 40, 80, 28, RAYWHITE);
    DrawText("Press ENTER to complete (stub)", 40, 130, 18, GRAY);
}
static bool IsDone(void) { return done; }
static void Shutdown(void) { }

const Game GameZombie = {
    .name = "ShotZombie",
    .init = Init,
    .update = Update,
    .draw = Draw,
    .isDone = IsDone,
    .shutdown = Shutdown,
};
