/**
 * main.js — 主流程控制器（State Machine）
 *
 * ★ 負責組員：【組長】
 *
 * 狀態流：
 *   IDLE（等待設定）
 *     -> WAITING（倒數計時中）
 *       -> RINGING（鬧鈴響 + 隨機出題）
 *         -> DONE（過關，鬧鐘關掉）
 *
 * 職責：
 *   1. 讀取使用者設定的時間，開始倒數
 *   2. 時間到 -> 播放鬧鈴 + 從 GameRegistry 隨機挑一個遊戲
 *   3. 遊戲通關（GameRegistry.notifyComplete）-> 關掉鬧鈴、顯示成功
 */

// ===== 狀態常數 =====
const STATE = {
  IDLE: "IDLE",       // 等待設定
  WAITING: "WAITING", // 倒數中
  RINGING: "RINGING", // 鬧鈴響 + 出題中
  DONE: "DONE",       // 完成
};

// ===== DOM 元素 =====
const $ = (id) => document.getElementById(id);
const els = {
  inputHour: $("inputHour"),
  inputMinute: $("inputMinute"),
  inputSecond: $("inputSecond"),
  btnStart: $("btnStart"),
  btnReset: $("btnReset"),
  statusText: $("statusText"),
  countdown: $("countdown"),
  currentGameName: $("currentGameName"),
  gameArea: $("gameArea"),
  gamePlaceholder: $("gamePlaceholder"),
  gameContainer: $("gameContainer"),
  successPanel: $("successPanel"),
  btnAgain: $("btnAgain"),
  setupPanel: $("setupPanel"),
  statusPanel: $("statusPanel"),
};

// ===== 主流程狀態 =====
let currentState = STATE.IDLE;
let countdownTimer = null;
let remainingSeconds = 0;
let activeGame = null; // 目前正在跑的遊戲物件

// ===== 初始化 =====
function init() {
  // 指派通關回調：遊戲通關時會呼叫
  GameRegistry.onComplete = onGameComplete;

  // 開始按鈕
  els.btnStart.addEventListener("click", onStart);

  // 重置按鈕
  els.btnReset.addEventListener("click", onReset);

  // 再玩一次
  els.btnAgain.addEventListener("click", onReset);

  // 快速測試按鈕
  document.querySelectorAll(".quick-tests .btn-small").forEach((btn) => {
    btn.addEventListener("click", () => {
      const sec = parseInt(btn.dataset.seconds, 10);
      setInputsToSeconds(sec);
    });
  });

  setState(STATE.IDLE);
}

/** 把時/分/秒輸入框設成總共 sec 秒（方便測試） */
function setInputsToSeconds(sec) {
  els.inputHour.value = Math.floor(sec / 3600);
  els.inputMinute.value = Math.floor((sec % 3600) / 60);
  els.inputSecond.value = sec % 60;
}

/** 切換狀態並更新 UI */
function setState(newState) {
  currentState = newState;
  switch (newState) {
    case STATE.IDLE:
      els.statusText.textContent = "等待設定";
      els.btnStart.disabled = false;
      break;
    case STATE.WAITING:
      els.statusText.textContent = "倒數中…";
      els.btnStart.disabled = true;
      break;
    case STATE.RINGING:
      els.statusText.textContent = "🔔 鬧鈴響中！快解題！";
      break;
    case STATE.DONE:
      els.statusText.textContent = "✅ 完成";
      break;
  }
}

// ===== 開始 =====
function onStart() {
  // 讀取設定的時間
  const h = clamp(parseInt(els.inputHour.value, 10) || 0, 0, 23);
  const m = clamp(parseInt(els.inputMinute.value, 10) || 0, 0, 59);
  const s = clamp(parseInt(els.inputSecond.value, 10) || 0, 0, 59);
  remainingSeconds = h * 3600 + m * 60 + s;

  if (remainingSeconds <= 0) {
    alert("請設定大於 0 秒的時間！");
    return;
  }

  // 解鎖音頻（需在用戶互動後）
  // Alarm 內部會處理

  setState(STATE.WAITING);
  els.gamePlaceholder.classList.remove("hidden");
  els.gameContainer.innerHTML = "";
  els.successPanel.classList.add("hidden");
  els.currentGameName.textContent = "";

  startCountdown();
}

/** 倒數計時 */
function startCountdown() {
  updateCountdownDisplay();
  countdownTimer = setInterval(() => {
    remainingSeconds--;
    updateCountdownDisplay();
    if (remainingSeconds <= 0) {
      clearInterval(countdownTimer);
      countdownTimer = null;
      triggerAlarm();
    }
  }, 1000);
}

/** 更新倒數顯示 HH:MM:SS */
function updateCountdownDisplay() {
  const h = Math.floor(remainingSeconds / 3600);
  const m = Math.floor((remainingSeconds % 3600) / 60);
  const s = remainingSeconds % 60;
  els.countdown.textContent =
    String(h).padStart(2, "0") + ":" +
    String(m).padStart(2, "0") + ":" +
    String(s).padStart(2, "0");
}

// ===== 鬧鈴觸發 =====
function triggerAlarm() {
  setState(STATE.RINGING);

  // 1. 播放鬧鈴
  Alarm.start();

  // 2. 隨機挑一個遊戲
  activeGame = GameRegistry.getRandom();
  if (!activeGame) {
    console.error("[main] 沒有註冊任何遊戲！");
    return;
  }

  els.currentGameName.textContent = "題目：" + activeGame.name;
  els.gamePlaceholder.classList.add("hidden");

  // 3. 掛載並開始遊戲
  activeGame.mount(els.gameContainer);
  activeGame.start();
}

// ===== 遊戲通關 =====
function onGameComplete() {
  // 1. 關掉鬧鈴
  Alarm.stop();

  // 2. 清理遊戲
  if (activeGame) {
    activeGame.stop();
    activeGame = null;
  }
  els.gameContainer.innerHTML = "";

  // 3. 顯示成功
  setState(STATE.DONE);
  els.currentGameName.textContent = "";
  els.successPanel.classList.remove("hidden");
}

// ===== 重置 =====
function onReset() {
  // 停止倒數
  if (countdownTimer) {
    clearInterval(countdownTimer);
    countdownTimer = null;
  }
  // 關鬧鈴
  Alarm.stop();
  // 清理遊戲
  if (activeGame) {
    activeGame.stop();
    activeGame = null;
  }

  // 重置 UI
  els.gameContainer.innerHTML = "";
  els.gamePlaceholder.classList.remove("hidden");
  els.successPanel.classList.add("hidden");
  els.currentGameName.textContent = "";
  els.countdown.textContent = "--:--:--";
  setState(STATE.IDLE);
}

// ===== 工具 =====
function clamp(val, min, max) {
  return Math.max(min, Math.min(max, val));
}

// ===== 啟動 =====
init();