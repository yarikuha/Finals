// 小遊戲註冊表：隨機挑選一個小遊戲。
#ifndef REGISTRY_H
#define REGISTRY_H

#include "games/game.h"

// 隨機回傳三個小遊戲之一（呼叫前需先 InitAudioDevice 或任意初始化，
// 內部使用 GetRandomValue）。
const Game *RegistryPickRandomGame(void);

#endif // REGISTRY_H
