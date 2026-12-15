/**
 * game256.js — 小遊戲 2：256（2048 簡化版）
 *
 * ★ 負責組員：【組長】
 * ★ 遊戲規則：
 *   - 經典 2048 玩法：4x4 方格，滑動時相同數字會合併
 *   - 每次滑動後隨機在空格產生一個 2 或 4
 *   - 達成 256 即過關（不用到 2048）
 *
 * ★ 操作方式：
 *   - 桌面：方向鍵 ↑ ↓ ← →
 *   - 手機：TouchEvent 滑動（上/下/左/右）
 *
 * ★ 你只需要實作 bottom 的 TODO 部分，
 *   不要更動 GameRegistry.register 的介面結構。
 */
GameRegistry.register({
  id: "game256",
  name: "256",

  // ===== 內部狀態 =====
  container: null,
  board: [],        // 4x4 二維陣列，0 代表空格
  size: 4,
  winTarget: 256,
  hasWon: false,

  /**
   * 【初始化】建立遊戲 UI 到 container
   * @param {HTMLElement} container
   */
  mount(container) {
    this.container = container;
    container.innerHTML = "";

    // TODO【組長】：這裡實作 256 遊戲
    // 建議：
    //   1. 建立 4x4 盤面（用 CSS Grid）
    //   2. 實作 board 資料結構與渲染函數 render()
    //   3. 實作滑動邏輯 move(direction)：
    //      - 向某方向壓縮 + 合併相同數字
    //      - 合併後在隨機空格生成 2 或 4
    //   4. 監聽方向鍵 / TouchEvent
    //   5. 每次移動後檢查是否有 >= 256 的格子 -> 過關

    // ---- 以下為「模擬通關」佔位，請替換成真正的 2048 邏輯 ----
    container.innerHTML = `
      <h3>🔢 256 遊戲（佔位版）</h3>
      <p style="color:#aaa;margin:10px 0;">
        這是佔位 UI。組長請實作真正的 2048 簡化版邏輯（目標 256）。
      </p>
      <button class="btn btn-primary" id="g256WinBtn">模擬通關</button>
    `;
    container.querySelector("#g256WinBtn").addEventListener("click", () => {
      GameRegistry.notifyComplete(); // 通知主流程：過關了！
    });
    // ---- 佔位版結束 ----
  },

  /**
   * 【開始】鬧鐘響時被呼叫
   */
  start() {
    // TODO【組長】：初始化 board、渲染、綁定輸入
    this.hasWon = false;
    console.log("[game256] 遊戲開始");
  },

  /**
   * 【清理】遊戲結束 / 重置時被呼叫
   */
  stop() {
    // TODO【組長】：移除方向鍵 / TouchEvent 監聽
    console.log("[game256] 遊戲清理");
  },
});