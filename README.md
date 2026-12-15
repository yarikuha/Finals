# ⏰ 起床鬧鐘挑戰（Wake-Up Alarm Challenge）

一個「必須解題才能關掉鬧鐘」的網頁遊戲。睡前設定時間，時間到了會響鈴並隨機出現小遊戲，**解完題鬧鐘才會關**。

---

## 🎮 遊戲流程

1. 睡前打開網頁，設定鬧鐘時間（時 / 分 / 秒），按「開始」。
2. 倒數計時中……
3. 時間到 → **系統響鈴** + **隨機出現一個小遊戲**。
4. 玩完（過關）→ 鬧鐘自動關掉，顯示成功。

## 🕹️ 三個小遊戲（隨機出一個）

| # | 遊戲 | 規則 | 負責組員 |
|---|------|------|----------|
| 1 | **翻牌配對** | 翻兩張牌，圖案相同即配對，全部配完過關 | 組員 A |
| 2 | **256** | 2048 簡化版，4x4 滑動合併，達成 **256** 過關 | 組長 |
| 3 | **ShotZombie** | 左右兩指反應，點對 +1 分、點錯停 1 秒，**30 秒內達 40 分**過關 | 組員 B |

---

## 👥 三人分工

| 組員 | 負責內容 | 檔案 |
|------|----------|------|
| **組長（你）** | 主流程、鬧鐘計時、整合 merge、Code Review、**256 遊戲** | `js/main.js`、`js/alarm.js`、`js/games/game256.js` |
| **組員 A** | **翻牌配對** + 共用 UI/CSS 美化 | `js/games/memory.js`、`css/style.css` |
| **組員 B** | **ShotZombie** + 音效 / 動畫優化 | `js/games/zombie.js` |

> **分工原則**：每人own一個獨立檔案，互不衝突，merge 時最順。
> 組長多負一個「整合 + Review」的角色，所以負責最簡單能先跑通的骨架。

---

## 📁 專案結構

```
Finals/
├── index.html              # 主頁面
├── css/
│   └── style.css           # 樣式（組員 A 可美化）
├── js/
│   ├── game-registry.js    # ★ 遊戲註冊表（協作橋樑，別動）
│   ├── alarm.js            # 鬧鈴音效（組長）
│   ├── main.js             # 主流程狀態機（組長）
│   └── games/
│       ├── memory.js       # 翻牌配對（組員 A）
│       ├── game256.js      # 256（組長）
│       └── zombie.js       # ShotZombie（組員 B）
└── README.md
```

---

## 🔌 遊戲介面規格（Interface Contract）★ 最重要

每個小遊戲都是「外掛」，只要註冊到 `GameRegistry` 並實作以下介面，
主流程就會自動隨機挑選、掛載、監聽通關。**三人照這個規格做，就能平行開發。**

```js
GameRegistry.register({
  id: "yourgame",          // 唯一 ID（英文，不可重複）
  name: "遊戲名稱",         // 顯示名稱（中文）

  mount(container) {       // 【初始化】建立 UI 到 container
    // container 是給你的 DOM 元素，用 container.innerHTML = "..."
  },

  start() {                // 【開始】鬧鐘響時被呼叫，遊戲正式開始
    // 重置狀態、開始計時、綁定輸入
  },

  stop() {                 // 【清理】遊戲結束 / 重置時被呼叫
    // ★ 務必清除 setInterval / 移除事件監聽，避免洩漏
  },
});
```

### 通關怎麼回報？

遊戲內部一旦達成過關條件，呼叫：

```js
GameRegistry.notifyComplete();   // 主流程會自動關掉鬧鐘
```

### 每個檔案都已附「模擬通關」佔位按鈕

骨架已可**直接執行整個流程**（設定時間 → 響鈴 → 出題 → 模擬通關 → 關鬧鐘）。
各組員只要把佔位按鈕換成真正的遊戲邏輯即可，**不用更動介面結構**。

---

## 🚀 如何執行

純靜態頁面，不需要 build：

- **方法 1**：直接用瀏覽器打開 `index.html`。
- **方法 2**（建議，避免 CORS 問題）：用本地伺服器
  ```bash
  # 若有 Python
  python -m http.server 8000
  # 或若有 Node
  npx serve
  ```
  然後開 `http://localhost:8000`。

> 提示：鬧鈴音效需要「用戶互動」後才能播放（瀏覽器 autoplay 政策）。
> 點「開始」按鈕就是用戶互動，所以音頻會被解鎖，沒問題。

---

## 🌿 Git 協作流程（依 AGENTS.md）

1. **禁止直接改 `main`**：每人先開自己的分支
   ```bash
   git checkout -b feat/memory-game      # 組員 A
   git checkout -b feat/zombie-game      # 組員 B
   git checkout -b feat/game256          # 組長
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

- [ ] 設定時間 → 按開始 → 倒數正常
- [ ] 時間到 → 鬧鈴響 + 隨機出一個遊戲
- [ ] 三個遊戲都能過關
- [ ] 過關後鬧鈴自動關掉
- [ ] 重置按鈕可回到初始狀態
- [ ] 手機版可正常操作（256 支援滑動、ShotZombie 支援點擊）