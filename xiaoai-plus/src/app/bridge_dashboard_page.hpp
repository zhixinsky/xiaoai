#pragma once

namespace xiaoai_plus::app {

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
@media(max-width:720px){.layout{display:block}aside{padding:15px 16px 8px;border-right:0;border-bottom:1px solid var(--line)}.brand{font-size:17px}.mark{width:31px;height:31px}
nav{grid-template-columns:repeat(3,minmax(0,1fr));gap:5px;margin-top:13px}nav button{text-align:center;padding:9px 4px;min-height:42px}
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
setInterval(() => {
  if (!document.hidden) { refreshStatus(); if (tab === 'history') refreshHistory(); }
}, 5000);
</script>
</body></html>)HTML";

}  // namespace xiaoai_plus::app
