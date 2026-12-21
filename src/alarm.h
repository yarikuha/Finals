// 鬧鐘核心：倒數計時 + 響鈴（嚴俐文 負責）。
#ifndef ALARM_H
#define ALARM_H

#include <stdbool.h>

// 初始化音訊與嗶聲（程式啟動時呼叫一次）。
void AlarmInit(void);

// 設定鬧鐘：從現在起 countdown 秒後響鈴。
// 最長可設定 23 小時 59 分（86340 秒），無 600 秒上限。
void AlarmSet(int countdown);

// 取消倒數（倒數畫面按 CANCEL 時呼叫）：
// 停止倒數但不響鈴，可回到設定畫面重新設定。
void AlarmCancel(void);

// 每幀呼叫；回傳 true 表示時間到、開始響鈴。
// 響鈴後會持續呼叫直到 AlarmStop()。
// 內部以 GetTime()（牆Clock時間）計時，視窗被擋住或最小化時倒數仍正確。
bool AlarmUpdate(void);

// 關掉鬧鐘（小遊戲過關時呼叫）。
void AlarmStop(void);

// 目前是否正在響鈴。
bool AlarmIsRinging(void);

// 剩餘秒數（給倒數畫面顯示）。
int AlarmRemaining(void);

// 釋放音訊資源（程式結束時呼叫）。
void AlarmShutdown(void);

#endif // ALARM_H
