// 小遊戲註冊表：隨機挑選一個小遊戲。
#include "games/registry.h"
#include "raylib.h"

const Game *RegistryPickRandomGame(void)
{
    const Game *pool[] = { &GameMemory, &Game256, &GameZombie };
    return pool[GetRandomValue(0, 2)];
}
