// 小遊戲統一介面：三個小遊戲（翻牌配對 / 256 / 喪屍射擊）
// 都實作同一組函式指標，讓 registry 能隨機挑選並統一驅動。
#ifndef GAME_H
#define GAME_H

#include <stdbool.h>

typedef struct Game {
    const char *name;              // 遊戲名稱（顯示用）
    void (*init)(void);            // 進入遊戲時呼叫（初始化狀態）
    void (*update)(float dt);      // 每幀更新邏輯
    void (*draw)(void);            // 每幀繪製畫面
    bool (*isDone)(void);          // 回傳 true 代表過關（鬧鐘可關）
    void (*shutdown)(void);        // 離開遊戲時呼叫（釋放資源）
} Game;

// 三個小遊戲的實作（各自由負責組員完成）
extern const Game GameMemory;      // 翻牌配對（組員 A）
extern const Game Game256;         // 256 簡化版（組長）
extern const Game GameZombie;      // ShotZombie（組員 B）

#endif // GAME_H
