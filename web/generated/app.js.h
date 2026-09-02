#pragma once
#include <Arduino.h>
// Generated from web/app.js — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char APP_JS[] PROGMEM = R"webasset(
const term = document.getElementById('term');
const cmd = document.getElementById('cmd');
const status = document.getElementById('status');
const drop = document.getElementById('drop');
const dot = document.getElementById('dot');
const wsstate = document.getElementById('wsstate');
let ws;
let currentView = 'serial';

function append(t, cls) {
  const s = document.createElement('span');
  if (cls) s.className = cls;
  s.textContent = t;
  term.appendChild(s);
  term.scrollTop = term.scrollHeight;
}

function makeChip(via, opts) {
  const chip = document.createElement('span');
  if (via === 'post') {
    const code = opts.code | 0;
    const ok = code >= 200 && code < 300;
    chip.className = 'chip post' + (ok ? ' ok' : ' err');
    chip.textContent = 'POST';
    chip.title = 'POST ' + code;
  } else {
    const dir = opts.dir || 'out';
    chip.className = 'chip ws ' + dir;
    chip.textContent = dir === 'in' ? 'WS ←' : 'WS →';
    chip.title = 'WebSocket ' + (dir === 'in' ? 'RX' : 'TX');
  }
  return chip;
}

function appendOut(text, via, httpCode) {
  const chip = via === 'post'
    ? makeChip('post', { code: httpCode })
    : makeChip('ws', { dir: 'out' });
  const body = document.createElement('span');
  body.className = 'in';
  body.textContent = text.endsWith('\n') ? text : text + '\n';
  term.appendChild(chip);
  term.appendChild(body);
  term.scrollTop = term.scrollHeight;
}

function appendRx(text) {
  const chip = makeChip('ws', { dir: 'in' });
  const body = document.createElement('span');
  body.className = 'rx';
  body.textContent = text;
  term.appendChild(chip);
  term.appendChild(body);
  term.scrollTop = term.scrollHeight;
}

function setWs(ok, text) {
  dot.className = 'dot' + (ok ? ' on' : '');
  wsstate.textContent = text;
}

function bytesToTerminalText(buf) {
  // Prefer UTF-8; fall back to latin1 so CP1251/binary never drops the socket.
  try {
    return new TextDecoder('utf-8', { fatal: true }).decode(buf);
  } catch (_) {
    return new TextDecoder('latin1').decode(buf);
  }
}

function connectWs() {
  const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  ws = new WebSocket(proto + '//' + location.hostname + ':81/');
  ws.binaryType = 'arraybuffer';
  ws.onopen = () => setWs(true, 'Serial online');
  ws.onclose = () => { setWs(false, 'Serial offline — reconnecting…'); setTimeout(connectWs, 1500); };
  ws.onerror = () => ws.close();
  ws.onmessage = (ev) => {
    if (typeof ev.data === 'string') appendRx(ev.data);
    else appendRx(bytesToTerminalText(ev.data));
  };
}

function takeCmd() {
  const t = cmd.value;
  if (!t) return null;
  cmd.value = '';
  return t;
}

function sendWs() {
  const t = takeCmd();
  if (t === null) return;
  if (!ws || ws.readyState !== 1) {
    appendOut(t, 'ws');
    append('(WebSocket offline)\n', 'err');
    return;
  }
  appendOut(t, 'ws');
  ws.send(t + '\n');
}

async function sendPost() {
  const t = takeCmd();
  if (t === null) return;
  try {
    const r = await fetch('/serial', {
      method: 'POST',
      headers: { 'Content-Type': 'text/plain' },
      body: t + '\n'
    });
    appendOut(t, 'post', r.status);
    if (!r.ok) {
      const txt = await r.text();
      append('(error: ' + (txt || r.statusText) + ')\n', 'err');
    }
  } catch (e) {
    appendOut(t, 'post', 0);
    append('(error: ' + e.message + ')\n', 'err');
  }
}

document.getElementById('sendWs').onclick = sendWs;
document.getElementById('sendPost').onclick = sendPost;
cmd.addEventListener('keydown', e => { if (e.key === 'Enter') { e.preventDefault(); sendWs(); } });
document.getElementById('clr').onclick = () => { term.textContent = ''; };

function closeMenus() {
  document.querySelectorAll('.nav-menu').forEach(m => m.classList.remove('open'));
}

function setView(view) {
  currentView = view;
  closeMenus();
  document.querySelectorAll('.overlay').forEach(el => el.classList.remove('open'));
  if (view === 'ota') {
    document.getElementById('panelOta').classList.add('open');
  } else if (view === 'nets') {
    document.getElementById('panelNets').classList.add('open');
    loadNets();
  }
  document.querySelectorAll('[data-view]').forEach(btn => {
    btn.classList.toggle('active', btn.dataset.view === view);
  });
}

document.querySelectorAll('.nav').forEach(nav => {
  const burger = nav.querySelector('.nav-burger');
  const menu = nav.querySelector('.nav-menu');
  burger.addEventListener('click', e => {
    e.stopPropagation();
    const wasOpen = menu.classList.contains('open');
    closeMenus();
    if (!wasOpen) menu.classList.add('open');
  });
  menu.addEventListener('click', e => e.stopPropagation());
});

document.addEventListener('click', closeMenus);

document.querySelectorAll('[data-view]').forEach(btn => {
  btn.addEventListener('click', () => setView(btn.dataset.view));
});

async function upload(file) {
  if (!file) return;
  const dropIdle = document.getElementById('dropIdle');
  const dropBusy = document.getElementById('dropBusy');
  const busyTitle = document.getElementById('busyTitle');
  const busyDetail = document.getElementById('busyDetail');
  const progressBar = document.getElementById('progressBar');
  const fileInput = document.getElementById('file');

  drop.classList.add('busy');
  dropIdle.hidden = true;
  dropBusy.hidden = false;
  busyTitle.textContent = 'Uploading firmware…';
  busyDetail.textContent = file.name + ' (' + file.size + ' bytes)';
  progressBar.classList.remove('indeterminate');
  progressBar.style.width = '0%';
  status.className = '';
  status.textContent = '';
  fileInput.disabled = true;

  const fd = new FormData();
  fd.append('firmware', file, file.name);

  try {
    let reachedHighProgress = false;
    await new Promise((resolve, reject) => {
      const xhr = new XMLHttpRequest();
      xhr.open('POST', '/update');
      xhr.timeout = 180000;
      xhr.upload.onprogress = (e) => {
        if (!e.lengthComputable) {
          progressBar.classList.add('indeterminate');
          return;
        }
        progressBar.classList.remove('indeterminate');
        const pct = Math.max(1, Math.round((e.loaded / e.total) * 100));
        if (pct >= 90) reachedHighProgress = true;
        progressBar.style.width = pct + '%';
        busyDetail.textContent = file.name + ' — ' + pct + '%';
      };
      xhr.onload = () => {
        if (xhr.status >= 200 && xhr.status < 300) resolve(xhr.responseText);
        else reject(new Error(xhr.responseText || ('HTTP ' + xhr.status)));
      };
      // After nearly complete upload, a drop often means the board rebooted
      xhr.onerror = () => {
        if (reachedHighProgress) resolve('');
        else reject(new Error('network interrupted'));
      };
      xhr.ontimeout = () => reject(new Error('timeout'));
      xhr.send(fd);
    });

    progressBar.classList.remove('indeterminate');
    progressBar.style.width = '100%';
    busyTitle.textContent = 'Firmware accepted';
    busyDetail.textContent = 'Device is rebooting…';
    status.className = 'ok';
    status.textContent = 'Waiting after reboot — the page will reload automatically';

    // Give the board time to enter reboot
    await new Promise(r => setTimeout(r, 4000));
    progressBar.classList.add('indeterminate');
    busyTitle.textContent = 'Waiting for device…';

    for (let i = 0; i < 45; i++) {
      try {
        const r = await fetch('/api/info', { cache: 'no-store' });
        if (r.ok) {
          busyTitle.textContent = 'Done';
          busyDetail.textContent = 'Reloading page…';
          status.className = 'ok';
          status.textContent = 'Device is back online';
          setTimeout(() => location.reload(), 400);
          return;
        }
      } catch (_) { /* still offline */ }
      busyDetail.textContent = 'attempt ' + (i + 1) + ' / 45';
      await new Promise(r => setTimeout(r, 2000));
    }
    status.className = 'err';
    status.textContent = 'Device did not respond — reload the page manually';
    drop.classList.remove('busy');
    dropIdle.hidden = false;
    dropBusy.hidden = true;
    fileInput.disabled = false;
  } catch (e) {
    status.className = 'err';
    status.textContent = 'OTA error: ' + e.message;
    drop.classList.remove('busy');
    dropIdle.hidden = false;
    dropBusy.hidden = true;
    fileInput.disabled = false;
    progressBar.classList.remove('indeterminate');
    progressBar.style.width = '0%';
  }
}

drop.addEventListener('dragover', e => { e.preventDefault(); drop.classList.add('over'); });
drop.addEventListener('dragleave', () => drop.classList.remove('over'));
drop.addEventListener('drop', e => {
  e.preventDefault();
  drop.classList.remove('over');
  upload(e.dataTransfer.files[0]);
});
document.getElementById('file').onchange = e => upload(e.target.files[0]);

function esc(s) {
  return String(s).replace(/[&<>"']/g, c => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));
}

async function loadNets() {
  const list = document.getElementById('netList');
  list.innerHTML = '<div class="empty">Loading…</div>';
  try {
    const r = await fetch('/api/networks');
    const j = await r.json();
    if (!j.networks || !j.networks.length) {
      list.innerHTML = '<div class="empty">No saved networks</div>';
      return;
    }
    list.innerHTML = '';
    j.networks.forEach(n => {
      const el = document.createElement('div');
      el.className = 'net';
      el.innerHTML = '<div><span class="name">' + esc(n.ssid) + '</span>' +
        (n.current ? '<span class="cur">current</span>' : '') +
        '</div><button class="danger" type="button">Delete</button>';
      el.querySelector('button').onclick = () => deleteNet(n.ssid);
      list.appendChild(el);
    });
  } catch (e) {
    list.innerHTML = '<div class="empty">Failed to load</div>';
  }
}

async function deleteNet(ssid) {
  if (!confirm('Delete network “' + ssid + '”?')) return;
  try {
    const r = await fetch('/api/networks', {
      method: 'DELETE',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ssid })
    });
    const j = await r.json();
    if (!j.ok) throw new Error(j.error || 'fail');
    loadNets();
  } catch (e) {
    alert('Could not delete: ' + e.message);
  }
}

fetch('/api/info').then(r => r.json()).then(j => {
  document.getElementById('title').textContent = j.host;
  document.title = j.host;
  document.getElementById('ip').textContent = j.ip;
  if (j.version) {
    document.getElementById('ver').textContent = j.version;
  }
}).catch(() => {});

function ago(ms, now) {
  if (!ms) return 'never';
  const s = Math.max(0, Math.round((now - ms) / 1000));
  if (s < 60) return s + 's ago';
  if (s < 3600) return Math.round(s / 60) + 'm ago';
  return Math.round(s / 3600) + 'h ago';
}

function updateBtWidget(connected) {
  const btDot = document.getElementById('btDot');
  const btLink = document.getElementById('btLink');
  if (!btDot || !btLink) return;
  btDot.className = 'dot' + (connected ? ' on' : '');
  btLink.textContent = connected ? 'BT: SPP open' : 'BT: SPP closed';
}

function updateBtDebug(j) {
  const el = document.getElementById('btDebug');
  if (!el) return;
  const now = j.uptime_ms || 0;
  const spp = !!(j.spp != null ? j.spp : j.connected);
  const bonds = j.bonds != null ? j.bonds : '?';
  const macs = Array.isArray(j.bond_macs) && j.bond_macs.length
    ? j.bond_macs.join(' ')
    : '—';
  el.innerHTML =
    'SPP <span class="' + (spp ? 'on' : 'off') + '">' + (spp ? 'open' : 'closed') + '</span>' +
    ' · bonds ' + bonds + ' [' + macs + ']' +
    ' · up ' + (j.spp_up || 0) + '/down ' + (j.spp_down || 0) +
    ' · restarts ' + (j.spp_restarts || 0) +
    ' · last ' + (j.last_event || '—') +
    ' · spp↑ ' + ago(j.last_spp_up_ms, now) +
    ' · spp↓ ' + ago(j.last_spp_down_ms, now) +
    ' · tip: OS “Connected” ≠ SPP; open COM → SPP open here';
}

async function loadBtConfig() {
  try {
    const r = await fetch('/api/bt', { cache: 'no-store' });
    const j = await r.json();
    const nameEl = document.getElementById('btName');
    const pinEl = document.getElementById('btPin');
    if (nameEl && document.activeElement !== nameEl) nameEl.value = j.name || '';
    if (pinEl && document.activeElement !== pinEl) pinEl.value = j.pin || '';
    const macEl = document.getElementById('btMac');
    if (macEl) macEl.textContent = j.mac || '—';
    updateBtWidget(!!(j.spp != null ? j.spp : j.connected));
    updateBtDebug(j);
  } catch (_) { /* ignore */ }
}

async function saveBtConfig() {
  const saveStatus = document.getElementById('saveStatus');
  saveStatus.className = 'save-status';
  saveStatus.textContent = 'Saving…';
  try {
    const r = await fetch('/api/bt', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({
        name: document.getElementById('btName').value.trim(),
        pin: document.getElementById('btPin').value.trim()
      })
    });
    const j = await r.json();
    if (!r.ok || !j.ok) throw new Error(j.error || ('HTTP ' + r.status));
    saveStatus.className = 'save-status ok';
    saveStatus.textContent = 'Saved';
    await loadBtConfig();
  } catch (e) {
    saveStatus.className = 'save-status err';
    saveStatus.textContent = e.message;
  }
}

document.getElementById('saveBt').onclick = saveBtConfig;

async function unpairBt() {
  if (!confirm('Clear Bluetooth bonds stored on the ESP32 and restart SPP?\nUse after “Forget this device” on the computer if re-pairing fails.')) return;
  const saveStatus = document.getElementById('saveStatus');
  saveStatus.className = 'save-status';
  saveStatus.textContent = 'Clearing…';
  try {
    const r = await fetch('/api/bt/unpair', { method: 'POST' });
    const j = await r.json();
    if (!r.ok || !j.ok) throw new Error(j.error || ('HTTP ' + r.status));
    saveStatus.className = 'save-status ok';
    saveStatus.textContent = 'Bonds cleared — pair from the computer again';
    await loadBtConfig();
  } catch (e) {
    saveStatus.className = 'save-status err';
    saveStatus.textContent = e.message;
  }
}

document.getElementById('unpairBt').onclick = unpairBt;

async function restartBt() {
  const saveStatus = document.getElementById('saveStatus');
  saveStatus.className = 'save-status';
  saveStatus.textContent = 'Restarting SPP…';
  try {
    const r = await fetch('/api/bt/restart', { method: 'POST' });
    const j = await r.json();
    if (!r.ok || !j.ok) throw new Error(j.error || ('HTTP ' + r.status));
    saveStatus.className = 'save-status ok';
    saveStatus.textContent = 'SPP restarted (bonds kept)';
    await loadBtConfig();
  } catch (e) {
    saveStatus.className = 'save-status err';
    saveStatus.textContent = e.message;
  }
}

document.getElementById('restartBt').onclick = restartBt;

async function rebootDevice() {
  if (!confirm('Reboot the device?')) return;
  const saveStatus = document.getElementById('saveStatus');
  saveStatus.className = 'save-status';
  saveStatus.textContent = 'Rebooting…';
  try {
    await fetch('/api/reboot', { method: 'POST' });
  } catch (_) { /* connection drops on reboot */ }
}

document.getElementById('reboot').onclick = rebootDevice;
loadBtConfig();
setInterval(loadBtConfig, 1000);

setView('serial');
connectWs();
)webasset";
