#pragma once

namespace xiaoai_plus::app {

inline constexpr char kBridgeRemoteMicScript[] = R"JS(
class Lx06Recorder extends AudioWorkletProcessor {
  constructor() {
    super();
    this.frame = new Float32Array(1024);
    this.used = 0;
    this.port.onmessage = () => {
      if (this.used) this.port.postMessage(this.frame.slice(0, this.used));
      this.port.postMessage('ended');
      this.used = 0;
    };
  }
  process(inputs) {
    const input = inputs[0]?.[0];
    if (!input) return true;
    for (const sample of input) {
      this.frame[this.used++] = sample;
      if (this.used === this.frame.length) {
        this.port.postMessage(this.frame, [this.frame.buffer]);
        this.frame = new Float32Array(1024);
        this.used = 0;
      }
    }
    return true;
  }
}
registerProcessor('lx06-recorder', Lx06Recorder);
)JS";

inline constexpr char kBridgeDashboardPage[] = R"HTML(<!doctype html>
<html lang="zh-CN">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>LX06 豆包</title>
<style>
:root{color-scheme:light;--ink:#15283a;--muted:#4e6271;--line:#dde8eb;--bg:#f2f6f7;--paper:#fff;--accent:#145a56;--wash:#e5f2ee}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.55 system-ui,"Microsoft YaHei",sans-serif}
button,input,textarea{font:inherit}button{cursor:pointer}button:disabled{cursor:wait;opacity:.55}[hidden]{display:none!important}
:focus-visible{outline:3px solid #a06a09;outline-offset:3px}
.layout{display:grid;grid-template-columns:216px minmax(0,1fr);min-height:100vh;max-width:1440px;margin:auto}
aside{padding:38px 22px;border-right:1px solid var(--line);background:#eaf2f2}
.brand{display:flex;align-items:center;gap:12px;font-weight:750;font-size:19px;white-space:nowrap}
.mark{display:grid;place-items:center;width:37px;height:37px;border-radius:11px;background:#143b42;color:#fff;font-size:15px;letter-spacing:-.04em}
nav{display:grid;gap:7px;margin-top:47px}nav button{padding:11px 12px;border:0;border-radius:9px;text-align:left;background:transparent;color:var(--muted);font-weight:650;white-space:nowrap}
nav button[aria-current="page"]{color:var(--accent);background:#d6ebe6}nav button:hover{background:#dfeeea}
main{width:100%;max-width:1090px;min-width:0;padding:42px clamp(22px,5vw,74px) 55px;margin:0 auto}
header{display:flex;justify-content:space-between;align-items:flex-start;gap:12px;margin-bottom:24px}
h1,h2,p{margin:0}h1{font-size:clamp(28px,4vw,39px);line-height:1.22;letter-spacing:-.04em}h2{font-size:17px}
.sub{margin-top:7px;color:var(--muted)}.status{align-self:center;display:inline-flex;align-items:center;gap:7px;color:var(--muted);background:var(--paper);border:1px solid var(--line);padding:7px 11px;border-radius:999px;white-space:nowrap;font-size:13px}
.status::before{content:"";width:7px;height:7px;border-radius:50%;background:#a37335}.status.online{color:var(--accent);background:var(--wash);border-color:#cae4dd}.status.online::before{background:#218473}
.metrics{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:13px;margin-bottom:24px}
.metric,.panel{background:var(--paper);border:1px solid var(--line);border-radius:15px;box-shadow:0 3px 10px #183c4510}
.metric{padding:14px 17px}.metric span{color:var(--muted);font-size:13px}.metric strong{display:block;margin-top:3px;font-size:20px;font-variant-numeric:tabular-nums}
.panel{padding:23px}.panel-head{display:flex;justify-content:space-between;align-items:center;gap:12px;margin-bottom:17px}.panel-head small{color:var(--muted)}
.ghost,.primary{min-height:42px;border-radius:9px;padding:8px 13px;font-weight:650;white-space:nowrap}
.ghost{border:1px solid var(--line);background:var(--paper);color:var(--ink)}.ghost:hover{background:var(--wash)}
.primary{border:1px solid var(--accent);color:#fff;background:var(--accent)}.primary:hover{background:#104743}
.messages{display:grid;gap:17px;max-height:520px;overflow:auto;overscroll-behavior:contain;padding-right:6px}
.entry{max-width:min(88%,650px);min-width:0;justify-self:start}.entry.user{justify-self:end}
.meta{display:flex;gap:8px;align-items:baseline;color:var(--muted);font-size:12px;margin-bottom:5px}.entry.user .meta{justify-content:flex-end}
.bubble{padding:11px 14px;border-radius:4px 13px 13px;background:#f0f4f6;white-space:pre-wrap;overflow-wrap:anywhere}
.user .bubble{background:var(--wash);border-radius:13px 4px 13px 13px}
.empty{padding:40px 10px;text-align:center;color:var(--muted)}.notice{color:var(--muted);min-height:24px;margin-top:12px;font-size:13px}
dl{margin:0}dl div{display:flex;justify-content:space-between;gap:14px;padding:11px 0;border-bottom:1px solid var(--line)}dl div:last-child{border:0}dd{margin:0;text-align:right;font-weight:650;font-variant-numeric:tabular-nums}
.fields{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:15px}.fields label{display:grid;gap:5px;color:var(--ink);font-weight:650}.fields .wide{grid-column:1/-1}
input,textarea{width:100%;border:1px solid #b8cbd1;background:#fcfefe;color:var(--ink);border-radius:9px;padding:9px 10px;min-height:42px}
textarea{min-height:112px;resize:vertical}.form-actions{display:flex;flex-wrap:wrap;align-items:baseline;gap:12px;margin-top:17px}.form-actions .notice{margin:0}
.talk-panel{text-align:center;padding:32px 18px}.talk-panel .sub{max-width:35rem;margin:8px auto 20px}
.ptt{min-height:60px;width:min(100%,260px);touch-action:none;user-select:none;-webkit-user-select:none}
.ptt.recording{background:#a33b26;border-color:#a33b26}.talk-secondary{display:flex;justify-content:center;gap:10px;margin-top:12px}
.talk-message{min-height:26px;margin-top:15px;font-weight:600}

@media(max-width:720px){.layout{display:block}aside{padding:15px 16px 8px;border-right:0;border-bottom:1px solid var(--line)}.brand{font-size:17px}.mark{width:31px;height:31px}
nav{grid-template-columns:repeat(4,minmax(0,1fr));gap:5px;margin-top:13px}nav button{text-align:center;padding:9px 4px;min-height:42px}
main{padding:22px 14px 36px}header{margin-bottom:17px}.metrics{gap:7px;margin-bottom:14px}.metric{padding:9px}.metric strong{font-size:17px}
.panel{padding:15px}.panel-head{gap:7px}.messages{max-height:55vh}.fields{grid-template-columns:repeat(2,minmax(0,1fr))}}
@media(max-width:360px){.fields{grid-template-columns:minmax(0,1fr)}.status{padding:5px 7px}}
</style>
</head>
<body>
<div class="layout">
<aside>
  <div class="brand"><span class="mark" aria-hidden="true">LX</span>LX06 豆包</div>
  <nav aria-label="页面">
    <button data-tab="history" aria-current="page">对话记录</button>
    <button data-tab="talk">手机喊话</button>
    <button data-tab="diagnostics">运行诊断</button>
    <button data-tab="configuration">设置</button>
  </nav>
</aside>
<main>
  <header><div><h1 id="title">对话记录</h1><p class="sub" id="subtitle">查看音箱最近识别的提问和豆包回复</p></div>
  <span class="status" id="connection" aria-live="polite">正在连接</span></header>
  <div class="metrics">
    <div class="metric"><span>会话状态</span><strong id="active">—</strong></div>
    <div class="metric"><span>今日 Token</span><strong id="usage">—</strong></div>
    <div class="metric"><span>唤醒到首音</span><strong id="latency">—</strong></div>
  </div>
  <section id="history" class="panel">
    <div class="panel-head"><div><h2>最近消息</h2><small>仅保留本次运行的最近 60 条文字</small></div><button class="ghost" id="clear" disabled>清空</button></div>
    <div class="messages" id="messages"><p class="empty">正在读取对话记录</p></div>
    <p class="notice" id="history-message" role="status"></p>
  </section>
  <section id="talk" class="panel talk-panel" hidden>
    <h2>对家里的音箱说</h2>
    <p class="sub">按住说话，松开发送。豆包的回复会在 LX06 播放，每段最多 15 秒。</p>
    <button class="primary ptt" id="push-to-talk" type="button" disabled>按住说话</button>
    <div class="talk-secondary"><button class="ghost" id="cancel-voice" type="button" disabled>取消录音</button>
    <button class="ghost" id="stop-voice" type="button" disabled>停止回复</button></div>
    <p id="talk-message" class="talk-message" role="status">正在查看音箱状态</p>
  </section>
  <section id="diagnostics" class="panel" hidden>
    <div class="panel-head"><h2>桥接状态</h2></div>
    <dl><div><dt>最近唤醒</dt><dd id="wake">—</dd></div><div><dt>最近识别分数</dt><dd id="score">—</dd></div>
    <div><dt>上行缺帧</dt><dd id="uplink">—</dd></div><div><dt>桥接断线</dt><dd id="disconnects">—</dd></div>
    <div><dt>播放队列丢块</dt><dd id="dropped">—</dd></div></dl>
  </section>
  <section id="configuration" class="panel" hidden>
    <div class="panel-head"><h2>语音与人设</h2></div>
    <form id="settings">
      <div class="fields">
        <label>拾音位移<input name="s32_shift" type="number" min="8" max="16" required><small>数值越低，拾音越灵敏</small></label>
        <label>播放增益<input name="playback_gain" type="number" min=".1" max="3" step=".01" required></label>
        <label>空闲退出（秒）<input name="idle_seconds" type="number" min="1" max="900" required></label>
        <label class="wide">豆包人设<textarea name="system_role" maxlength="1500" required></textarea></label>
      </div>
      <div class="form-actions"><button class="primary" id="save" disabled>保存设置</button><p class="notice" id="settings-message" role="status">保存后重启容器生效。</p></div>
    </form>
  </section>
</main></div>
<script>
const byId = id => document.getElementById(id);
const form = byId('settings');
const messages = byId('messages');
const clear = byId('clear');
const save = byId('save');
let tab = 'history', rendered = '', clearing = false, historyRevision = 0;
const subtitles = {
  history: '查看音箱最近识别的提问和豆包回复',
  talk: '用手机提问，让豆包在 LX06 上回答',
  diagnostics: '查看本次运行的唤醒与音频传输情况',
  configuration: '设置保存后，下次重启服务时生效'
};
function write(id, value) { byId(id).textContent = value; }
for (const button of document.querySelectorAll('nav button')) {
  button.onclick = () => {
    for (const other of document.querySelectorAll('nav button')) other.removeAttribute('aria-current');
    button.setAttribute('aria-current', 'page');
    for (const id in subtitles) byId(id).hidden = id !== button.dataset.tab;
    tab = button.dataset.tab;
    write('title', button.textContent);
    write('subtitle', subtitles[tab]);
    if (tab === 'history') refreshHistory();
    if (tab === 'talk') refreshTalk();
    else if (capture) finishRecording(false);
  };
}
async function get(path) {
  const response = await fetch(path, {cache:'no-store'});
  if (!response.ok) throw new Error('读取失败');
  return response.json();
}
async function refreshStatus() {
  const connection = byId('connection');
  try {
    const status = await get('/api/status');
    connection.classList.toggle('online', status.connected);
    write('connection', status.connected ? '音箱在线' : '音箱离线');
    write('active', status.active ? '进行中' : '空闲');
    write('usage', status.usage == null ? '—' : Number(status.usage).toLocaleString());
    write('latency', status.latency == null ? '—' : status.latency + ' ms');
    write('wake', status.wake ? new Date(status.wake * 1000).toLocaleTimeString() : '—');
    write('score', status.score == null ? '—' : status.score.toFixed(3));
    for (const key of ['uplink','disconnects','dropped']) write(key, status[key]);
  } catch {
    connection.classList.remove('online');
    write('connection','状态不可用');
  }
}
function renderHistory(items) {
  const next = JSON.stringify(items);
  if (next === rendered) return;
  const follow = !rendered || messages.scrollHeight - messages.scrollTop - messages.clientHeight < 48;
  const fragment = document.createDocumentFragment();
  if (!items.length) {
    const empty = document.createElement('p');
    empty.className = 'empty';
    empty.textContent = '还没有对话。可以喊“豆包豆包”开始。';
    fragment.append(empty);
  }
  for (const item of items) {
    const entry = document.createElement('article');
    const user = item.role === 'user';
    entry.className = user ? 'entry user' : 'entry';
    const meta = document.createElement('div');
    const who = document.createElement('strong');
    const time = document.createElement('time');
    const bubble = document.createElement('div');
    meta.className = 'meta';
    who.textContent = user ? '你' : '豆包';
    const date = new Date(item.time * 1000);
    time.dateTime = date.toISOString();
    time.textContent = date.toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'});
    bubble.className = 'bubble';
    bubble.textContent = item.text;
    meta.append(who, time);
    entry.append(meta, bubble);
    fragment.append(entry);
  }
  messages.replaceChildren(fragment);
  rendered = next;
  clear.disabled = !items.length;
  if (follow) messages.scrollTop = messages.scrollHeight;
}
async function refreshHistory() {
  if (clearing) return;
  const revision = historyRevision;
  try {
    const items = await get('/api/history');
    if (!clearing && revision === historyRevision) {
      renderHistory(items);
      write('history-message','');
    }
  } catch { write('history-message','暂时无法读取记录。'); }
}
clear.onclick = async () => {
  if (!confirm('清空本次运行的对话记录？')) return;
  clearing = true;
  ++historyRevision;
  clear.disabled = true;
  try {
    const response = await fetch('/api/history', {method:'POST',headers:{'X-LX06-Settings':'clear-history'}});
    if (!response.ok) throw new Error();
    renderHistory([]);
    write('history-message','已清空。');
  } catch {
    clear.disabled = false;
    write('history-message','清空失败，请重试。');
  } finally { clearing = false; }
};
async function loadSettings() {
  try {
    const data = await get('/api/settings');
    for (const [key, value] of Object.entries(data.saved)) {
      form.elements[key].value = key === 'playback_gain' ? Number(value).toFixed(2) : value;
    }
    if (!data.saved_readable) write('settings-message','保存文件无效，显示当前生效值。');
    else if (JSON.stringify(data.active) !== JSON.stringify(data.saved))
      write('settings-message','设置已保存，等待重启。');
    save.disabled = false;
  } catch { write('settings-message','读取设置失败。'); }
}
form.onsubmit = async event => {
  event.preventDefault();
  save.disabled = true;
  const data = Object.fromEntries(new FormData(form));
  for (const key of ['s32_shift','playback_gain','idle_seconds']) data[key] = Number(data[key]);
  try {
    const response = await fetch('/api/settings', {
      method:'POST',headers:{'Content-Type':'application/json','X-LX06-Settings':'save'},body:JSON.stringify(data)
    });
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || '保存失败。');
    write('settings-message','已保存。重启容器后生效。');
  } catch (error) { write('settings-message',error.message || '保存失败。'); }
  finally { save.disabled = false; }
};
refreshStatus(); refreshHistory(); loadSettings();

const pushToTalk = byId('push-to-talk');
const cancelVoice = byId('cancel-voice');
const stopVoice = byId('stop-voice');
const authHeader = {'X-LX06-Settings':'remote-voice'};
const recordingLimit = 15;
const securelyRecordable = isSecureContext && !!navigator.mediaDevices?.getUserMedia &&
  typeof AudioWorkletNode !== 'undefined';
const remoteStates = {
  queued:'录音已发送', connecting:'正在连接豆包', waiting:'豆包正在处理',
  speaking:'正在 LX06 播报', done:'播报完成', stopped:'已停止',
  failed:'这次没有完成，请重试'
};
const remoteBusy = new Set(['queued','connecting','waiting','speaking']);
let capture = null, sending = false, available = false, remoteState = 'idle';
let localNotice = '', noticeUntil = 0;
function renderTalk() {
  const busy = remoteBusy.has(remoteState);
  pushToTalk.disabled = !capture && (!securelyRecordable || !available || busy || sending);
  pushToTalk.classList.toggle('recording', !!capture?.node && !capture.finishing);
  pushToTalk.textContent = capture?.node && !capture.finishing ? '松开发送' :
    capture ? '正在打开麦克风' : sending ? '正在发送' : '按住说话';
  cancelVoice.disabled = !capture || capture.finishing;
  stopVoice.disabled = !busy;
  write('talk-message', !securelyRecordable ? '请从 HTTPS 页面打开手机麦克风。' :
    capture?.node && !capture.finishing ? '正在录音 · 最多 15 秒' :
    capture ? '正在准备录音' : sending ? '正在发送录音' :
    Date.now() < noticeUntil ? localNotice :
    remoteStates[remoteState] || (available ? '音箱就绪' : '音箱忙或暂不可用'));
}
function notice(text) {
  localNotice = text;
  noticeUntil = Date.now() + 4500;
  renderTalk();
}
async function refreshTalk() {
  try {
    const result = await get('/api/remote-voice');
    remoteState = result.state;
    available = result.available;
    renderTalk();
  } catch {
    available = false;
    notice('暂时无法连接控制台。');
  }
}
async function beginRecording() {
  if (capture || sending || !securelyRecordable || !available || remoteBusy.has(remoteState)) return;
  const item = {context:null,stream:null,node:null,parts:[],samples:0,timer:null,
                finishing:false,accept:false,resolveEnd:null};
  capture = item;
  noticeUntil = 0;
  renderTalk();
  try {
    item.context = new AudioContext();
    await item.context.resume();
    if (item.finishing) return;
    item.stream = await navigator.mediaDevices.getUserMedia({
      audio:{channelCount:{ideal:1},echoCancellation:true,noiseSuppression:true},video:false
    });
    if (item.finishing) { item.stream.getTracks().forEach(track => track.stop()); return; }
    await item.context.audioWorklet.addModule('/remote-mic.js');
    if (item.finishing) return;
    item.node = new AudioWorkletNode(item.context, 'lx06-recorder', {channelCount:1});
    item.source = item.context.createMediaStreamSource(item.stream);
    item.mute = item.context.createGain();
    item.mute.gain.value = 0;
    item.node.port.onmessage = event => {
      if (event.data === 'ended') { if (item.resolveEnd) item.resolveEnd(); return; }
      const remaining = item.context.sampleRate * recordingLimit - item.samples;
      if (remaining <= 0 || (item.finishing && !item.accept)) return;
      const block = event.data.length > remaining ? event.data.slice(0,remaining) : event.data;
      item.parts.push(block);
      item.samples += block.length;
      if (item.samples >= item.context.sampleRate * recordingLimit && !item.finishing) finishRecording(true);
    };
    item.source.connect(item.node).connect(item.mute).connect(item.context.destination);
    item.timer = setTimeout(() => finishRecording(true), recordingLimit * 1000);
    renderTalk();
  } catch {
    if (!item.finishing) {
      await finishRecording(false);
      notice('无法打开麦克风，请检查浏览器权限。');
    }
  }
}
function pcm16(item) {
  const input = new Float32Array(item.samples);
  let cursor = 0;
  for (const part of item.parts) { input.set(part,cursor); cursor += part.length; }
  const ratio = item.context.sampleRate / 16000;
  const count = Math.min(240000, Math.floor(input.length / ratio));
  const data = new DataView(new ArrayBuffer(count * 2));
  for (let i = 0; i < count; i++) {
    const start = Math.floor(i * ratio);
    const end = Math.min(input.length, Math.max(start + 1, Math.floor((i + 1) * ratio)));
    let sum = 0;
    for (let index = start; index < end; index++) sum += input[index];
    const sample = Math.max(-1, Math.min(1, sum / (end - start)));
    data.setInt16(i * 2, Math.round(sample * (sample < 0 ? 32768 : 32767)), true);
  }
  return data.buffer;
}
async function finishRecording(send) {
  const item = capture;
  if (!item || item.finishing) return;
  item.finishing = true;
  item.accept = send;
  clearTimeout(item.timer);
  if (item.source) item.source.disconnect();
  if (item.stream) item.stream.getTracks().forEach(track => track.stop());
  if (item.node && send) {
    await new Promise(resolve => {
      item.resolveEnd = resolve;
      item.node.port.postMessage('flush');
      setTimeout(resolve, 250);
    });
  }
  const body = send && item.node ? pcm16(item) : null;
  if (item.node) { item.node.disconnect(); item.node.port.close(); }
  if (item.context && item.context.state !== 'closed') void item.context.close().catch(() => {});
  capture = null;
  if (!send) { notice('已取消录音。'); return; }
  if (!body || body.byteLength < 6400) {
    notice('录音太短，请按住后再说。'); return;
  }
  sending = true;
  renderTalk();
  try {
    const response = await fetch('/api/remote-voice', {method:'POST',
      headers:{...authHeader,'Content-Type':'application/octet-stream'},body});
    const result = await response.json();
    if (!response.ok) throw new Error(result.error || '发送失败。');
    remoteState = result.state;
    available = false;
  } catch (error) { notice(error.message || '发送失败。'); }
  finally { sending = false; renderTalk(); refreshTalk(); }
}
pushToTalk.onpointerdown = event => {
  if (!event.isPrimary || event.button !== 0) return;
  event.preventDefault();
  pushToTalk.setPointerCapture(event.pointerId);
  beginRecording();
};
pushToTalk.onpointerup = event => { if (event.isPrimary) finishRecording(true); };
pushToTalk.onpointercancel = () => finishRecording(false);
pushToTalk.onlostpointercapture = () => finishRecording(false);
pushToTalk.onkeydown = event => {
  if ((event.key === ' ' || event.key === 'Enter') && !event.repeat) {
    event.preventDefault(); beginRecording();
  }
};
pushToTalk.onkeyup = event => {
  if (event.key === ' ' || event.key === 'Enter') { event.preventDefault(); finishRecording(true); }
};
cancelVoice.onclick = () => finishRecording(false);
document.addEventListener('visibilitychange', () => {
  if (document.hidden) finishRecording(false);
});
stopVoice.onclick = async () => {
  try {
    const response = await fetch('/api/remote-voice/stop', {method:'POST',headers:authHeader});
    if (!response.ok) throw new Error();
    remoteState = (await response.json()).state;
    renderTalk();
  } catch { notice('停止失败，请重试。'); }
};
setInterval(() => { if (!document.hidden && tab === 'talk') refreshTalk(); }, 1500);

setInterval(() => {
  if (!document.hidden) { refreshStatus(); if (tab === 'history') refreshHistory(); }
}, 5000);
</script>
</body></html>)HTML";

}  // namespace xiaoai_plus::app
