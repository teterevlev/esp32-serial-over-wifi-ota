#pragma once
#include <Arduino.h>
// Generated from web/portal.js — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char PORTAL_JS[] PROGMEM = R"webasset(
const hn = location.hostname || 'device';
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
      list.innerHTML = '<div class="net">No networks found — refresh the page</div>';
      return;
    }
    nets.forEach(n => {
      const el = document.createElement('div');
      el.className = 'net';
      el.innerHTML = '<span>' + n.ssid.replace(/[<>&]/g,c=>({ '<':'&lt;','>':'&gt;','&':'&amp;' }[c])) +
        (n.open ? ' <span class="rssi">open</span>' : '') +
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
    list.innerHTML = '<div class="net">Scan failed</div>';
  }
}

go.onclick = async () => {
  if (!selected) return;
  go.disabled = true;
  go.innerHTML = '<span class="spin"></span>Connecting…';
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
      show('Connected to “' + selected + '”. Join that Wi‑Fi network and open http://' + j.host + '.local/', true);
      go.innerHTML = 'Done';
    } else {
      show(j.error || 'Could not connect', false);
      go.disabled = false;
      go.textContent = 'Connect';
    }
  } catch (e) {
    show('Lost contact with the device — it may already be on your network. Open http://' +
      document.getElementById('hn').textContent.replace('-setup','') + '.local/  (or oleg-maket-…)', true);
  }
};

scan();
setInterval(scan, 12000);

fetch('/api/info').then(r => r.json()).then(j => {
  if (j.version) {
    document.getElementById('ver').textContent = j.version;
  }
}).catch(() => {});
)webasset";
