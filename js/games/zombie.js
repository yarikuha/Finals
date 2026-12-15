/**
 * zombie.js — 小遊戲 3：ShotZombie（左右反應射擊）
 *
 * ★ 負責組員：【組員 B】
 * ★ 遊戲規則：
 *   - 只用「左、右」兩根手指（兩顆按鈕 / 兩半畫面）
 *   - 靶（殭屍）會隨機出現在左邊或右邊
 *   - 點對邊 = +1 分；點錯邊 = 停 1 秒（罰站）
 *   - 目標：30 秒內達到 40 分即過關
 *
 * ★ 你只需要實作 bottom 的 TODO 部分，
 *   不要更動 GameRegistry.register 的介面結構。
 */
GameRegistry.register({
  id: "zombie",
  name: "ShotZombie",

  // ===== 內部狀態 =====
  container: null,
  score: 0,
  timeLeft: 30,
  targetSide: null,   // 'left' | 'right'
  frozen: false,      // 按錯罰站中
  timerId: null,

  /**
   * 【初始化】建立遊戲 UI 到 container
   * @param {HTMLElement} container
   */
  mount(container) {
    this.container = container;
    container.innerHTML = "";

    // TODO【組員 B】：這裡實作 ShotZombie 遊戲
    // 建議：
    //   1. 畫面切左右兩半（或兩顆大按鈕）
    //   2. 靶隨機出現在左/右（用 emoji 🧟 或色塊）
    //   3. 點對 -> score++，並立刻換下一靶
    //   4. 點錯 -> frozen=true，停 1 秒後恢復
    //   5. 倒數 30 秒；時間到檢查 score >= 40 是否過關
    //   6. 即時顯示分數與剩餘時間

    // ---- 以下為「模擬通關」佔位，請替換成真正的反應邏輯 ----
    container.innerHTML = `
      <h3>🧟 ShotZombie（佔位版）</h3>
      <p style="color:#aaa;margin:10px 0;">
        這是佔位 UI。組員 B 請實作真正的左右反應射擊邏輯
        （30 秒內達 40 分，點錯停 1 秒）。
      </p>
      <button class="btn btn-primary" id="zombieWinBtn">模擬通關</button>
    `;
    container.querySelector("#zombieWinBtn").addEventListener("click", () => {
      GameRegistry.notifyComplete(); // 通知主流程：過關了！
    });
    // ---- 佔位版結束 ----
  },

  /**
   * 【開始】鬧鐘響時被呼叫
   */
  start() {
    // TODO【組員 B】：重置分數/時間、開始倒數、生成第一靶
    this.score = 0;
    this.timeLeft = 30;
    this.frozen = false;
    console.log("[zombie] 遊戲開始");
  },

  /**
   * 【清理】遊戲結束 / 重置時被呼叫
   */
  stop() {
    // TODO【組員 B】：清除倒數計時器 timerId、移除事件
    if (this.timerId) {
      clearInterval(this.timerId);
      this.timerId = null;
    }
    console.log("[zombie] 遊戲清理");
  },
});