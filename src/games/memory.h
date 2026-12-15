/*******************************************************************************************
 * memory.h - 小遊戲 1：翻牌配對（C + Raylib 版）
 *
 * ★ 負責組員：【組員 B】（feat/card-flip 分支）
 *
 * 整合方式：本小遊戲透過統一介面 Game 接進主程式。
 *   - 實例 export 為 const Game GameMemory（宣告於 games/game.h），
 *     由 registry 隨機挑選、main.c 狀態機統一驅動（init/update/draw/isDone/shutdown）。
 *   - 負責組員只需實作 Game 介面，不必再對外提供獨立 API。
 *
 * 獨立試玩：
 *   - int PlayMemoryGame(void)：自行開窗（800x450）玩到通關或關窗，
 *     回傳 0 通關、1 中途關窗。僅供 -DTEST_MEMORY 獨立測試 .exe 使用。
 *******************************************************************************************/
#ifndef GAMES_MEMORY_H
#define GAMES_MEMORY_H

#include "games/game.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 阻塞式獨立試玩入口：自行開窗玩到通關或關窗。
 * 回傳：0 = 通關；1 = 玩家中途關閉視窗 */
int PlayMemoryGame(void);

#ifdef __cplusplus
}
#endif

#endif /* GAMES_MEMORY_H */
