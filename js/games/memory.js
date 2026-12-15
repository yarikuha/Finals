/**
 * memory.js — 小遊戲 1：翻牌配對
 *
 * ★ 負責組員：【組員 A】
 * ★ 遊戲規則：
 *   - 場上有多張背面朝上的牌，兩兩一組（配對）
 *   - 玩家每次翻兩張，若圖案相同則配對成功（保持打開）
 *   - 全部配對完成 = 過關
 *
 * ★ 你只需要實作 bottom 的 TODO 部分，
 *   不要更動 GameRegistry.register 的介面結構。
 */
GameRegistry.register({
  id: "memory",
  name: "翻牌配對",

  // ===== 內部狀態 =====
  container: null,
  cards: [],
  flipped: [],
  matchedCount: 0,
  totalPairs: 0,

  /**
   * 【初始化】建立遊戲 UI 到 container
   * @param {HTMLElement} container - 要掛載遊戲的 DOM 元素
   */
  mount(container) {
    this.container = container;
    container.innerHTML = "";

    // TODO【組員 A】：這裡實作翻牌配對的 UI
    // 建議：
    //   1. 建立一個標題 "<h3>翻牌配對</h3>"
    //   2. 建立一個盤面容器（例如 4x4 = 8 對牌）
    //   3. 每張牌用 <div class="card"> 表示，內含正面/背面
    //   4. 牌面圖案可用 emoji（🍎🍌🍇🍓🍑🍒🥝🍉）
    //   5. 綁定 click 事件：翻牌、判斷配對

    // ---- 以下為「模擬通關」佔位，請替換成真正的翻牌邏輯 ----
    container.innerHTML = `
      <h3>🃏 翻牌配對（佔位版）</h3>
      <p style="color:#aaa;margin:10px 0;">
        這是佔位 UI。組員 A 請實作真正的翻牌配對邏輯。
      </p>
      <button class="btn btn-primary" id="memoryWinBtn">模擬通關</button>
    `;
    container.querySelector("#memoryWinBtn").addEventListener("click", () => {
      GameRegistry.notifyComplete(); // 通知主流程：過關了！
    });
    // ---- 佔位版結束 ----
  },

  /**
   * 【開始】鬧鐘響時被呼叫，遊戲正式開始
   */
  start() {
    // TODO【組員 A】：重置遊戲狀態、開始計時（若需）、洗牌等
    console.log("[memory] 遊戲開始");
  },

  /**
   * 【清理】遊戲結束 / 重置時被呼叫
   * 必須移除所有事件監聽器與計時器，避免記憶體洩漏
   */
  stop() {
    // TODO【組員 A】：清理計時器、移除事件
    console.log("[memory] 遊戲清理");
    this.flipped = [];
    this.matchedCount = 0;
  },
});