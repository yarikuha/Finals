/**
 * game-registry.js — 遊戲註冊表（主流程與小遊戲之間的橋樑）
 *
 * ★ 三人協作核心：每個小遊戲只要「註冊」並實作統一介面，
 *   主流程（main.js）就會自動隨機挑選、掛載、並監聽通關事件。
 *
 * 每個遊戲必須實作的介面（Interface Contract）：
 *   {
 *     id:    'memory',        // 唯一 ID（英文，不可重複）
 *     name:  '翻牌配對',       // 顯示名稱（中文）
 *     mount(container) {},    // 【初始化】建立遊戲 UI 到 container 裡
 *     start() {},             // 【開始】鬧鐘響時被呼叫，遊戲正式開始
 *     stop() {},              // 【清理】遊戲結束 / 重置時被呼叫，移除監聽與計時器
 *   }
 *
 *   通關時，遊戲內部要呼叫：
 *     GameRegistry.notifyComplete()
 *   主流程收到後會自動關掉鬧鐘。
 */
const GameRegistry = {
  games: [],

  /** 註冊一個小遊戲 */
  register(game) {
    // 基本防呆：確認有實必要的方法
    ["id", "name", "mount", "start", "stop"].forEach((key) => {
      if (!game[key]) {
        console.error(`[GameRegistry] 遊戲 "${game.id || "?"}" 缺少必要欄位: ${key}`);
      }
    });
    this.games.push(game);
  },

  /** 隨機取得一個遊戲（完全隨機） */
  getRandom() {
    if (this.games.length === 0) return null;
    return this.games[Math.floor(Math.random() * this.games.length)];
  },

  /** 通關回調（由 main.js 指派） */
  onComplete: null,

  /** 遊戲通關時呼叫，通知主流程 */
  notifyComplete() {
    if (typeof this.onComplete === "function") {
      this.onComplete();
    }
  },
};