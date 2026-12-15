/**
 * alarm.js — 鬧鈴音效模組
 * 負責：播放 / 停止 鬧鈴聲（用 Web Audio API 產生，不需外部檔案）
 *
 * Usage:
 *   Alarm.start()  // 開始響鈴
 *   Alarm.stop()   // 停止響鈴
 */
const Alarm = (function () {
  let audioCtx = null;
  let ringing = false;
  let beepTimer = null;

  /** 取得 / 建立 AudioContext（需在用戶互動後呼叫） */
  function getCtx() {
    if (!audioCtx) {
      audioCtx = new (window.AudioContext || window.webkitAudioContext)();
    }
    if (audioCtx.state === "suspended") {
      audioCtx.resume();
    }
    return audioCtx;
  }

  /** 發出一聲「逼」 */
  function beep() {
    const ctx = getCtx();
    const osc = ctx.createOscillator();
    const gain = ctx.createGain();

    osc.type = "square";
    osc.frequency.value = 880; // 高頻 ALERT 聲

    gain.gain.setValueAtTime(0.25, ctx.currentTime);
    gain.gain.exponentialRampToValueAtTime(0.001, ctx.currentTime + 0.25);

    osc.connect(gain);
    gain.connect(ctx.destination);

    osc.start(ctx.currentTime);
    osc.stop(ctx.currentTime + 0.25);
  }

  /** 開始響鈴（每 0.5 秒逼一聲） */
  function start() {
    if (ringing) return;
    ringing = true;
    getCtx(); // 確保音頻解鎖
    beep();
    beepTimer = setInterval(beep, 500);
    document.body.classList.add("ringing");
  }

  /** 停止響鈴 */
  function stop() {
    if (!ringing) return;
    ringing = false;
    clearInterval(beepTimer);
    beepTimer = null;
    document.body.classList.remove("ringing");
  }

  /** 是否正在響鈴 */
  function isRinging() {
    return ringing;
  }

  return { start, stop, isRinging };
})();