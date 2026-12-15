// 背景繪製模組：Pixel Night Sky（像素星空風）。
// 負責畫星空、像素月亮與日出天空，讓 main.c 專心處理狀態機與 UI。
#ifndef SKY_H
#define SKY_H

// 初始化星星位置（程式啟動時呼叫一次；星星位置固定，每次執行都一樣）。
void SkyInit(void);

// 畫夜晚星空背景（含閃爍星星與像素月亮）。
// dim：0.0～1.0，數值越大背景越暗（倒數畫面用較高的值營造「深夜」感）。
void DrawNightSky(float dim);

// 畫日出天空背景（暖黃→橘色漸層 + 像素太陽），用於起床成功畫面。
void DrawSunriseSky(void);

#endif // SKY_H