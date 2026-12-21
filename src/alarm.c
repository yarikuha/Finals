// 鬧鐘核心：倒數計時 + 響鈴（嚴俐文 負責）。
// 響鈴使用程式產生的方波嗶聲，不需外部音效檔。
#include "alarm.h"
#include "raylib.h"
#include <math.h>
#include <stdlib.h>

#define BEEP_FREQ     880.0f   // 嗶聲頻率（Hz）
#define BEEP_INTERVAL 0.5f     // 每 0.5 秒響一次
#define BEEP_DURATION 0.15f    // 每次響 0.15 秒

static Sound  beep;            // 預先載入的嗶聲
static bool   audioReady = false;
static double remaining = 0.0; // 剩餘秒數（用 double 確保長倒數的準確性）
static bool   ringing = false;
static bool   counting = false;      // 是否正在倒數中
static double endTime = 0.0;         // 倒數結束的牆Clock時刻（GetTime() 基準）
static double lastBeepTime = 0.0;    // 上次響鈴的牆Clock時刻

// 產生一段方波嗶聲的 Wave 資料。
static Wave MakeBeepWave(void)
{
    const unsigned int rate = 44100;
    const unsigned int samples = (unsigned int)(rate * BEEP_DURATION);
    float *data = (float *)MemAlloc(samples * sizeof(float));
    for (unsigned int i = 0; i < samples; i++)
    {
        float t = (float)i / rate;
        // 方波 + 淡出，避免爆音
        float env = 1.0f - (float)i / samples;
        data[i] = ((sinf(2.0f * PI * BEEP_FREQ * t) >= 0.0f) ? 0.3f : -0.3f) * env;
    }
    Wave wave = { 0 };
    wave.frameCount = samples;
    wave.sampleRate = rate;
    wave.sampleSize = 32;
    wave.channels = 1;
    wave.data = data;
    return wave;
}

void AlarmInit(void)
{
    if (audioReady) return;
    InitAudioDevice();
    Wave wave = MakeBeepWave();
    beep = LoadSoundFromWave(wave);
    UnloadWave(wave);
    SetSoundVolume(beep, 0.6f);
    audioReady = true;
}

void AlarmSet(int countdown)
{
    // 以牆Clock時間記錄結束時刻：倒數不受視窗被擋住、最小化或幀率節流影響。
    endTime = GetTime() + (double)countdown;
    remaining = (double)countdown;
    ringing = false;
    counting = true;
}

void AlarmCancel(void)
{
    remaining = 0.0;
    ringing = false;
    counting = false;
    StopSound(beep);   // 若已響鈴也一併停止（安全機制）
}

bool AlarmUpdate(void)
{
    // 用 GetTime()（真實流逝時間）計算，而非每幀累加 dt：
    // 視窗被其他視窗擋住時 raylib 幀率會被節流，dt 會趨近 0，
    // 若用 dt 累加倒數就會停住；牆Clock計時則不受影響。
    double now = GetTime();

    if (ringing)
    {
        // 週期性播放嗶聲（同樣用牆Clock時間，被擋住時仍會持續響）
        if (now - lastBeepTime >= BEEP_INTERVAL)
        {
            lastBeepTime = now;
            PlaySound(beep);
        }
        return true;
    }

    if (counting)
    {
        remaining = endTime - now;
        if (remaining <= 0.0)
        {
            remaining = 0.0;
            counting = false;
            ringing = true;
            lastBeepTime = now;   // 立即響第一聲
            PlaySound(beep);
            return true;
        }
    }
    return false;
}

void AlarmStop(void)
{
    ringing = false;
    StopSound(beep);
}

bool AlarmIsRinging(void) { return ringing; }

int AlarmRemaining(void) { return (int)ceil(remaining); }

void AlarmShutdown(void)
{
    if (!audioReady) return;
    UnloadSound(beep);
    CloseAudioDevice();
    audioReady = false;
}
