#pragma once
#include <Arduino.h>
// Generated from web/app.js — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char APP_JS[] PROGMEM = R"webasset(
const status = document.getElementById('status');
const drop = document.getElementById('drop');
const dot = document.getElementById('dot');
const wsstate = document.getElementById('wsstate');
const lampsEl = document.getElementById('lamps');
const btnSet = document.getElementById('btnSet');
const btnClear = document.getElementById('btnClear');
const hint = document.getElementById('hint');

let ws;
let currentView = 'lamps';
let pins = [];
let state = [];
const selected = new Set();

function setWs(ok, text) {
  dot.className = 'dot' + (ok ? ' on' : '');
  wsstate.textContent = text;
}

function applyState(msg) {
  if (!msg || !Array.isArray(msg.pins) || !Array.isArray(msg.state)) return;
  pins = msg.pins.map(Number);
  state = msg.state.map(v => !!Number(v));
  renderLamps();
}

function renderLamps() {
  lampsEl.innerHTML = '';
  pins.forEach((pin, i) => {
    const el = document.createElement('button');
    el.type = 'button';
    el.className = 'lamp' + (state[i] ? ' on' : '') + (selected.has(i) ? ' selected' : '');
    el.dataset.index = String(i);
    el.title = 'pin ' + pin;
    el.innerHTML = '<span class="bulb" aria-hidden="true"></span><span class="label">' + i + '</span>';
    el.setAttribute('aria-pressed', selected.has(i) ? 'true' : 'false');
    el.onclick = () => {
      if (selected.has(i)) selected.delete(i);
      else selected.add(i);
      updateHint();
      renderLamps();
    };
    lampsEl.appendChild(el);
  });
  updateHint();
}

function updateHint() {
  const n = selected.size;
  hint.textContent = n
    ? ('Selected: ' + [...selected].sort((a, b) => a - b).join(', '))
    : 'Select lamps, then Set — or Clear all';
  btnSet.disabled = n === 0;
}

async function postSet() {
  const arr = [...selected].sort((a, b) => a - b);
  if (!arr.length) return;
  btnSet.disabled = true;
  try {
    const r = await fetch('/set', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify(arr)
    });
    if (!r.ok) throw new Error(await r.text() || ('HTTP ' + r.status));
    selected.clear();
    updateHint();
    renderLamps();
  } catch (e) {
    alert('Set failed: ' + e.message);
    updateHint();
  }
}

async function postClear() {
  btnClear.disabled = true;
  try {
    const r = await fetch('/clear', { method: 'POST' });
    if (!r.ok) throw new Error(await r.text() || ('HTTP ' + r.status));
    selected.clear();
    updateHint();
    renderLamps();
  } catch (e) {
    alert('Clear failed: ' + e.message);
  } finally {
    btnClear.disabled = false;
  }
}

btnSet.onclick = postSet;
btnClear.onclick = postClear;

function connectWs() {
  const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  ws = new WebSocket(proto + '//' + location.hostname + ':81/');
  ws.binaryType = 'arraybuffer';
  ws.onopen = () => setWs(true, 'Lamps online');
  ws.onclose = () => { setWs(false, 'Lamps offline — reconnecting…'); setTimeout(connectWs, 1500); };
  ws.onerror = () => ws.close();
  ws.onmessage = (ev) => {
    try {
      const text = typeof ev.data === 'string'
        ? ev.data
        : new TextDecoder('utf-8').decode(ev.data);
      applyState(JSON.parse(text));
    } catch (_) { /* ignore */ }
  };
}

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
  applyState(j);
}).catch(() => {});

setView('lamps');
connectWs();
)webasset";
