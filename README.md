# ⏰ 起床鬧鐘挑戰（Wake-Up Alarm Challenge）

一個「必須玩完小遊戲才能關掉鬧鐘」的**桌面遊戲**（C + Raylib）。
睡前設定時間，時間到了會響鈴並隨機出現一款小遊戲，**過關後鬧鐘才會自動關掉**。

視覺風格：Pixel Night Sky（像素星空）——設定與倒數是午夜藍星空，起床成功切換為暖色日出。

---

## 🎮 遊戲流程

```
SETUP（選擇模式 + 設定時間）→ COUNTDOWN（倒數）→ RINGING（響鈴 + 小遊戲）→ DONE（過關）
```

1. 啟動程式，先選擇模式，再設定時間，按「START」。
2. 倒數計時中……（可按 CANCEL 取消回到設定畫面）。
3. 時間到 → **系統響鈴** + **隨機挑選一款小遊戲**。
4. 玩完（過關）→ 鬧鐘自動關掉，進入日出畫面，可按「BACK HOME」再玩一次。

### ⏰ 兩種設定模式

| 模式 | 設定內容 | 說明 |
|------|----------|------|
| **倒計時模式**（COUNTDOWN） | 時長（例如 8 小時 0 分） | 從按下 START 的時刻開始倒數，時長到就響鈴 |
| **鬧鐘模式**（ALARM CLOCK） | 目標時間（例如 7:00） | **滾動時間軸**選時間，連結**電腦時間**自動換算：目標時間今天已過會自動算到明天 |

> 鬧鐘模式採「wake me up at __:__」滾動時間軸：可拖曳、滾動滑鼠滾輪，或用**鍵盤左右鍵切換小時／分鐘輪、上下鍵調整**；畫面右上角顯示「現在電腦時間」方便對照。

---

## 🕹️ 三個小遊戲（每次隨機出一個）

| # | 遊戲 | 規則 | 負責組員 |
|---|------|------|----------|
| 1 | **翻牌配對**（Memory Match） | 4x4 盤面 16 張牌（8 種圖案各兩張），翻兩張圖案相同即配對，8 對全部配完過關 | Yun |
| 2 | **256** | 簡化版 2048：4x4 盤面方向鍵滑動合併，任一數字達 **256** 過關；死局自動重置 | Yun |
| 3 | **ShotZombie** | 喪屍隨機從左/右側出現，點對側 +1 分、點錯停頓 0.5 秒，**30 秒內達 25 分**過關；失敗自動重來 | 許紘寧 |

---

## 👥 三人分工

| 組員 | 負責內容 | 檔案 |
|------|----------|------|
| **許紘寧（組長）** | C 語言骨架、主流程狀態機、**ShotZombie**、整合與合併（merge）、Code Review | `src/main.c`、`src/games/game.h`、`src/games/registry.c`、`src/games/zombie.c`、`CMakeLists.txt` |
| **嚴俐文** | **鬧鐘核心**（倒數計時 + 響鈴）、像素星空 / 日出背景 | `src/alarm.c`、`src/alarm.h`、`src/sky.c`、`src/sky.h` |
| **Yun** | **翻牌配對**、**256** | `src/games/memory.c`、`src/games/memory.h`、`src/games/game256.c` |

> **分工原則**：每人負責獨立檔案，互不衝突；小遊戲透過統一介面 `Game` 接進主程式，可平行開發。

---

## 📁 專案結構

```
Finals/
├── CMakeLists.txt           # 建置設定（CMake + 內嵌 Raylib 靜態連結）
├── build.bat                # 小遊戲獨立試玩建置腳本（-DTEST_MEMORY）
├── external/
│   └── raylib/              # 內嵌 Raylib 6.2（標頭檔 + libraylib.a + LICENSE）
│       ├── include/
│       └── lib/
└── src/
    ├── main.c               # 主程式與狀態機（許紘寧）
    ├── alarm.c / alarm.h    # 鬧鐘核心：倒數 + 響鈴（嚴俐文）
    ├── sky.c / sky.h        # 像素星空 / 日出背景（嚴俐文）
    └── games/
        ├── game.h           # ★ 小遊戲統一介面 Game（協作橋樑）
        ├── registry.c       # ★ 遊戲註冊表：隨機挑選（協作橋樑）
        ├── memory.c / memory.h   # 翻牌配對（Yun）
        ├── game256.c        # 256 簡化版（Yun）
        └── zombie.c         # ShotZombie（許紘寧）
```

---

## 🔌 遊戲介面規格（Interface Contract）★ 最重要

每個小遊戲都是「外掛」，只要 export 一個 `const Game` 並實作以下介面，
主程式就會自動隨機挑選、掛載、監聽通關。**三人照這個規格做，就能平行開發。**

```c
// src/games/game.h
typedef struct Game {
    const char *name;          // 遊戲名稱（顯示用）
    void (*init)(void);        // 進入遊戲時呼叫（初始化狀態）
    void (*update)(float dt);  // 每幀更新邏輯
    void (*draw)(void);        // 每幀繪製畫面
    bool (*isDone)(void);      // 回傳 true 代表過關（鬧鐘可關）
    void (*shutdown)(void);    // 離開遊戲時呼叫（釋放資源）
} Game;
```

### 通關怎麼回報？

`isDone()` 回傳 `true` 即可——主程式狀態機偵測到後會自動 `AlarmStop()` 關掉鬧鐘。

### 獨立試玩（不啟動主程式）

- 翻牌配對：`build.bat` 產出 `build\memory_test.exe`（`-DTEST_MEMORY`）。
- 256：`gcc -DTEST_256 ...` 單獨編譯 `src\games\game256.c`。
- 各檔案的獨立 `main()` 都以 `#ifdef` 包起來，與主程式一起編譯不會衝突。

---

## 🚀 如何建置與執行

### 需求

- **CMake** ≥ 3.16
- **MinGW-w64 gcc**（支援 C11；請確認 `gcc --version` 為 GCC 11+，
  舊版 Dev-Cpp 的 gcc 3.x 無法編譯）
- Raylib **不需另外下載**：已內嵌 `external/raylib/`（預編譯靜態庫，靜態連結產出單一 exe，無 DLL 依賴）。

### 建置（在 repo 根目錄執行）

```bat
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_C_COMPILER=gcc
cmake --build build
```

> 注意：`CMakeLists.txt` 用 GLOB 收集 `src/*.c`，**新增原始檔後必須重新執行 cmake 設定**，否則新檔不會被編入。

### 執行

```bat
build\WakeUpAlarmChallenge.exe
```

### 快速測試模式（跳過設定畫面）

```bat
build\WakeUpAlarmChallenge.exe quick
```

→ 直接以 **10 秒倒數**開始，方便快速測試響鈴與完整流程。

---

## 🌿 Git 協作流程（依 AGENTS.md）

1. **禁止直接改 `main`**：每人先開自己的分支
   ```bash
   git checkout -b feat/<branch-name>
   ```
2. 完成後 commit（**繁體中文、50 字內**）：
   ```
   feat: 新增翻牌配對小遊戲
   ```
3. 推送並開 PR，**由組長 Review 後合併**：
   ```bash
   git push -u origin HEAD
   ```
4. PR 內文需含：【功能摘要】【主要變更內容】【影響範圍】【測試方法】。

---

## ✅ 驗收清單（Gate Check）

- [ ] 設定時間 → 按 START → 倒數正常
- [ ] 時間到 → 鬧鈴響 + 隨機出一款遊戲
- [ ] 三款遊戲都能過關
- [ ] 過關後鬧鈴自動關掉，進入日出畫面
- [ ] BACK HOME 可回到設定畫面再玩一次
- [ ] `quick` 快速測試模式可正常跑完整流程
- [ ] 建置零警告（`-Wall -Wextra -Werror`）
