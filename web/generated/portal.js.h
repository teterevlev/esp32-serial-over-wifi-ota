#pragma once
#include <Arduino.h>
// Generated from web/portal.js — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char PORTAL_JS[] PROGMEM = R"webasset(
const hn = location.hostname || 'устройство';
document.getElementById('hn').textContent = hn;
let selected = '';
const list = document.getElementById('list');
const go = document.getElementById('go');
const msg = document.getElementById('msg');

function show(t, ok) {
  msg.className = 'msg ' + (ok ? 'ok' : 'err');
  msg.textContent = t;
}

async function scan() {
  try {
    const r = await fetch('/api/scan');
    const nets = await r.json();
    list.innerHTML = '';
    if (!nets.length) {
      list.innerHTML = '<div class="net">Сети не найдены — обновите страницу</div>';
      return;
    }
    nets.forEach(n => {
      const el = document.createElement('div');
      el.className = 'net';
      el.innerHTML = '<span>' + n.ssid.replace(/[<>&]/g,c=>({ '<':'&lt;','>':'&gt;','&':'&amp;' }[c])) +
        (n.open ? ' <span class="rssi">открытая</span>' : '') +
        '</span><span class="rssi">' + n.rssi + ' dBm</span>';
      el.onclick = () => {
        [...list.children].forEach(x => x.classList.remove('sel'));
        el.classList.add('sel');
        selected = n.ssid;
        go.disabled = false;
      };
      list.appendChild(el);
    });
  } catch (e) {
    list.innerHTML = '<div class="net">Ошибка сканирования</div>';
  }
}

go.onclick = async () => {
  if (!selected) return;
  go.disabled = true;
  go.innerHTML = '<span class="spin"></span>Подключение…';
  show('', true);
  msg.style.display = 'none';
  try {
    const r = await fetch('/api/connect', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ ssid: selected, pass: document.getElementById('pass').value })
    });
    const j = await r.json();
    if (j.ok) {
      show('Подключено к «' + selected + '». Подключитесь к этой Wi‑Fi сети и откройте http://' + j.host + '.local/', true);
      go.innerHTML = 'Готово';
    } else {
      show(j.error || 'Не удалось подключиться', false);
      go.disabled = false;
      go.textContent = 'Подключить';
    }
  } catch (e) {
    show('Связь с устройством потеряна — оно, возможно, уже в вашей сети. Откройте http://' +
      document.getElementById('hn').textContent.replace('-setup','') + '.local/  (или oleg-maket-…)', true);
  }
};

scan();
setInterval(scan, 12000);
)webasset";
