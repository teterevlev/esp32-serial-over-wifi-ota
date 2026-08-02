#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <WebSocketsServer.h>

// Задаётся сборкой: -DDEVICE_ID=42  (см. build.sh)
#ifndef DEVICE_ID
#define DEVICE_ID 1
#endif

#define _STR_HELPER(x) #x
#define _STR(x) _STR_HELPER(x)
#define DEVICE_ID_STR _STR(DEVICE_ID)

static const char *kHostname = "oleg-maket-" DEVICE_ID_STR;
static const char *kApSsidPrefix = "oleg-maket-" DEVICE_ID_STR "-setup";

static constexpr uint16_t kHttpPort = 80;
static constexpr uint16_t kDnsPort = 53;
static constexpr uint16_t kWsPort = 81;
static constexpr uint32_t kStaTimeoutMs = 20000;

WebServer server(kHttpPort);
DNSServer dnsServer;
WebSocketsServer webSocket(kWsPort);
Preferences prefs;

bool portalMode = false;
String savedSsid;
String savedPass;

static void startStaServices();

// ---------- HTML: captive portal ----------
static const char PORTAL_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wi‑Fi — oleg-maket</title>
<style>
  :root { --bg:#0f1419; --card:#1a2332; --fg:#e7ecf3; --muted:#8b9bb4; --acc:#3d9cf0; --ok:#3dd68c; --err:#f07178; }
  * { box-sizing:border-box; }
  body { margin:0; font:15px/1.45 system-ui,sans-serif; background:var(--bg); color:var(--fg);
    min-height:100vh; display:flex; align-items:flex-start; justify-content:center; padding:24px 16px; }
  .wrap { width:100%; max-width:420px; }
  h1 { font-size:1.25rem; margin:0 0 4px; }
  p { color:var(--muted); margin:0 0 20px; }
  .list { display:flex; flex-direction:column; gap:8px; margin-bottom:16px; }
  .net { background:var(--card); border:1px solid #2a3648; border-radius:10px; padding:12px 14px;
    cursor:pointer; display:flex; justify-content:space-between; align-items:center; }
  .net:hover, .net.sel { border-color:var(--acc); }
  .rssi { color:var(--muted); font-size:12px; }
  label { display:block; color:var(--muted); font-size:12px; margin-bottom:6px; }
  input { width:100%; padding:12px 14px; border-radius:10px; border:1px solid #2a3648;
    background:var(--card); color:var(--fg); font-size:15px; margin-bottom:14px; }
  input:focus { outline:none; border-color:var(--acc); }
  button { width:100%; padding:12px; border:0; border-radius:10px; background:var(--acc);
    color:#fff; font-weight:600; font-size:15px; cursor:pointer; }
  button:disabled { opacity:.5; cursor:default; }
  .msg { margin-top:14px; padding:12px; border-radius:10px; display:none; }
  .msg.ok { display:block; background:#143526; color:var(--ok); }
  .msg.err { display:block; background:#3a1c22; color:var(--err); }
  .spin { display:inline-block; width:14px; height:14px; border:2px solid #fff3; border-top-color:#fff;
    border-radius:50%; animation:s .7s linear infinite; vertical-align:-2px; margin-right:8px; }
  @keyframes s { to { transform:rotate(360deg); } }
</style>
</head>
<body>
<div class="wrap">
  <h1>Настройка Wi‑Fi</h1>
  <p id="sub">Выберите сеть для <b id="hn"></b></p>
  <div class="list" id="list"><div class="net">Сканирование…</div></div>
  <label>Пароль</label>
  <input id="pass" type="password" placeholder="пароль сети" autocomplete="current-password">
  <button id="go" disabled>Подключить</button>
  <div class="msg" id="msg"></div>
</div>
<script>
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
</script>
</body>
</html>
)HTML";

// ---------- HTML: main app (terminal + OTA) ----------
static const char APP_HTML[] PROGMEM = R"HTML(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>oleg-maket</title>
<style>
  :root { --bg:#0b0e12; --panel:#141a22; --fg:#d7dde8; --muted:#7f8da3; --acc:#4da3ff; --line:#243041; --ok:#3dd68c; --err:#f07178; }
  * { box-sizing:border-box; }
  body { margin:0; font:14px/1.4 ui-sans-serif,system-ui,sans-serif; background:var(--bg); color:var(--fg);
    height:100vh; display:grid; grid-template-rows:auto 1fr auto; }
  header { display:flex; align-items:center; justify-content:space-between; gap:12px;
    padding:12px 16px; border-bottom:1px solid var(--line); background:var(--panel); }
  header h1 { margin:0; font-size:15px; font-weight:600; letter-spacing:.02em; }
  header .meta { color:var(--muted); font-size:12px; }
  #term { margin:0; padding:14px 16px; overflow:auto; font:13px/1.45 ui-monospace,SFMono-Regular,Menlo,Consolas,monospace;
    white-space:pre-wrap; word-break:break-word; background:#07090c; color:#c6d0de; }
  #term .in { color:#9ad1ff; }
  footer { border-top:1px solid var(--line); background:var(--panel); padding:10px 12px; display:flex; flex-direction:column; gap:10px; }
  .row { display:flex; gap:8px; }
  #cmd { flex:1; padding:10px 12px; border-radius:8px; border:1px solid var(--line); background:#0e131a; color:var(--fg);
    font:13px ui-monospace,Menlo,Consolas,monospace; }
  #cmd:focus { outline:none; border-color:var(--acc); }
  button { padding:10px 14px; border:0; border-radius:8px; background:var(--acc); color:#fff; font-weight:600; cursor:pointer; }
  button.ghost { background:transparent; border:1px solid var(--line); color:var(--fg); }
  #drop { border:1px dashed var(--line); border-radius:10px; padding:14px; text-align:center; color:var(--muted);
    transition:border-color .15s, background .15s; }
  #drop.over { border-color:var(--acc); background:#132033; color:var(--fg); }
  #drop strong { color:var(--fg); }
  #status { font-size:12px; color:var(--muted); min-height:1.2em; }
  #status.ok { color:var(--ok); }
  #status.err { color:var(--err); }
  .dot { display:inline-block; width:8px; height:8px; border-radius:50%; background:#555; margin-right:6px; }
  .dot.on { background:var(--ok); }
</style>
</head>
<body>
<header>
  <div>
    <h1 id="title">oleg-maket</h1>
    <div class="meta"><span class="dot" id="dot"></span><span id="wsstate">WebSocket…</span>
      · IP <span id="ip">—</span></div>
  </div>
  <button class="ghost" id="clr" type="button">Очистить</button>
</header>
<pre id="term"></pre>
<footer>
  <div class="row">
    <input id="cmd" placeholder="отправить в Serial…" autocomplete="off" spellcheck="false">
    <button id="send" type="button">↵</button>
  </div>
  <div id="drop">
    <strong>OTA</strong> — перетащите .bin сюда или
    <label style="color:var(--acc);cursor:pointer;text-decoration:underline">
      выберите файл<input id="file" type="file" accept=".bin,application/octet-stream" hidden>
    </label>
  </div>
  <div id="status"></div>
</footer>
<script>
const term = document.getElementById('term');
const cmd = document.getElementById('cmd');
const status = document.getElementById('status');
const drop = document.getElementById('drop');
const dot = document.getElementById('dot');
const wsstate = document.getElementById('wsstate');
let ws;

function append(t, cls) {
  const s = document.createElement('span');
  if (cls) s.className = cls;
  s.textContent = t;
  term.appendChild(s);
  term.scrollTop = term.scrollHeight;
}

function setWs(ok, text) {
  dot.className = 'dot' + (ok ? ' on' : '');
  wsstate.textContent = text;
}

function connectWs() {
  const proto = location.protocol === 'https:' ? 'wss:' : 'ws:';
  ws = new WebSocket(proto + '//' + location.hostname + ':81/');
  ws.binaryType = 'arraybuffer';
  ws.onopen = () => setWs(true, 'Serial online');
  ws.onclose = () => { setWs(false, 'Serial offline — reconnect…'); setTimeout(connectWs, 1500); };
  ws.onerror = () => ws.close();
  ws.onmessage = (ev) => {
    if (typeof ev.data === 'string') append(ev.data);
    else append(new TextDecoder().decode(ev.data));
  };
}

function sendLine() {
  const t = cmd.value;
  if (!t || !ws || ws.readyState !== 1) return;
  append(t + '\n', 'in');
  ws.send(t + '\n');
  cmd.value = '';
}

document.getElementById('send').onclick = sendLine;
cmd.addEventListener('keydown', e => { if (e.key === 'Enter') { e.preventDefault(); sendLine(); } });
document.getElementById('clr').onclick = () => { term.textContent = ''; };

async function upload(file) {
  if (!file) return;
  status.className = '';
  status.textContent = 'Загрузка ' + file.name + ' (' + file.size + ' байт)…';
  const fd = new FormData();
  fd.append('firmware', file, file.name);
  try {
    const r = await fetch('/update', { method: 'POST', body: fd });
    const txt = await r.text();
    if (!r.ok) throw new Error(txt || ('HTTP ' + r.status));
    status.className = 'ok';
    status.textContent = 'Прошивка принята, перезагрузка…';
  } catch (e) {
    status.className = 'err';
    status.textContent = 'Ошибка OTA: ' + e.message;
  }
}

drop.addEventListener('dragover', e => { e.preventDefault(); drop.classList.add('over'); });
drop.addEventListener('dragleave', () => drop.classList.remove('over'));
drop.addEventListener('drop', e => {
  e.preventDefault();
  drop.classList.remove('over');
  const f = e.dataTransfer.files[0];
  upload(f);
});
document.getElementById('file').onchange = e => upload(e.target.files[0]);

fetch('/api/info').then(r => r.json()).then(j => {
  document.getElementById('title').textContent = j.host;
  document.title = j.host;
  document.getElementById('ip').textContent = j.ip;
}).catch(() => {});

connectWs();
</script>
</body>
</html>
)HTML";

static bool isCaptiveProbe(const String &uri) {
  return uri == "/generate_204" || uri == "/gen_204" || uri == "/hotspot-detect.html" ||
         uri == "/library/test/success.html" || uri == "/connecttest.txt" ||
         uri == "/ncsi.txt" || uri == "/fwlink" || uri == "/redirect" ||
         uri == "/canonical.html" || uri == "/success.txt";
}

static void sendPortal() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", PORTAL_HTML);
}

static void sendApp() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", APP_HTML);
}

static void handleRoot() {
  if (portalMode) {
    sendPortal();
  } else {
    sendApp();
  }
}

static void handleCaptive() {
  if (portalMode) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(200, "text/plain", "OK");
  }
}

static void handleScan() {
  // Асинхронно: не блокируем надолго — WiFi.scanNetworks уже мог быть запущен
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    server.send(200, "application/json", "[]");
    return;
  }
  if (n < 0) {
    WiFi.scanNetworks(true, true);
    server.send(200, "application/json", "[]");
    return;
  }

  String json = "[";
  // уникальные SSID, лучший RSSI
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool betterExists = false;
    for (int j = 0; j < n; j++) {
      if (j != i && WiFi.SSID(j) == ssid && WiFi.RSSI(j) > WiFi.RSSI(i)) {
        betterExists = true;
        break;
      }
    }
    if (betterExists) continue;
    if (json.length() > 1) json += ",";
    json += "{\"ssid\":\"";
    for (size_t c = 0; c < ssid.length(); c++) {
      char ch = ssid[c];
      if (ch == '"' || ch == '\\') json += '\\';
      json += ch;
    }
    json += "\",\"rssi\":";
    json += String(WiFi.RSSI(i));
    json += ",\"open\":";
    json += (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "true" : "false";
    json += "}";
  }
  json += "]";
  WiFi.scanDelete();
  WiFi.scanNetworks(true, true);
  server.send(200, "application/json", json);
}

static bool tryConnectSta(const String &ssid, const String &pass, uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(kHostname);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(200);
  }
  return WiFi.status() == WL_CONNECTED;
}

static void handleConnect() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"нет тела\"}");
    return;
  }
  String body = server.arg("plain");
  // простой разбор {"ssid":"...","pass":"..."}
  String ssid, pass;
  int si = body.indexOf("\"ssid\"");
  int pi = body.indexOf("\"pass\"");
  auto extract = [](const String &b, int keyPos) -> String {
    if (keyPos < 0) return "";
    int colon = b.indexOf(':', keyPos);
    int q1 = b.indexOf('"', colon + 1);
    int q2 = b.indexOf('"', q1 + 1);
    if (q1 < 0 || q2 < 0) return "";
    String v = b.substring(q1 + 1, q2);
    v.replace("\\\"", "\"");
    v.replace("\\\\", "\\");
    return v;
  };
  ssid = extract(body, si);
  pass = extract(body, pi);
  if (ssid.isEmpty()) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"пустой SSID\"}");
    return;
  }

  Serial.printf("[wifi] connect → %s\r\n", ssid.c_str());
  dnsServer.stop();

  // Временно STA+AP, чтобы ответить клиенту
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < kStaTimeoutMs) {
    delay(200);
    yield();
  }

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP);
    dnsServer.start(kDnsPort, "*", WiFi.softAPIP());
    server.send(200, "application/json",
                "{\"ok\":false,\"error\":\"не удалось подключиться (таймаут/пароль)\"}");
    return;
  }

  prefs.putString("ssid", ssid);
  prefs.putString("pass", pass);
  savedSsid = ssid;
  savedPass = pass;

  String resp = String("{\"ok\":true,\"host\":\"") + kHostname +
                "\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  server.send(200, "application/json", resp);
  delay(500);

  portalMode = false;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  startStaServices();
  Serial.printf("[wifi] OK %s → %s.local (%s)\r\n", ssid.c_str(), kHostname,
                WiFi.localIP().toString().c_str());
}

static void handleInfo() {
  String json = String("{\"host\":\"") + kHostname + "\",\"id\":\"" DEVICE_ID_STR "\",\"ip\":\"" +
                (portalMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) +
                "\",\"mode\":\"" + String(portalMode ? "portal" : "sta") + "\"}";
  server.send(200, "application/json", json);
}

static void handleUpdate() {
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    Serial.printf("[ota] start: %s\r\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      Serial.printf("[ota] success: %u bytes\r\n", upload.totalSize);
    } else {
      Update.printError(Serial);
    }
  }
}

static void handleUpdateDone() {
  if (Update.hasError()) {
    server.send(500, "text/plain", "OTA failed");
  } else {
    server.send(200, "text/plain", "OK");
    delay(200);
    ESP.restart();
  }
}

static void handleNotFound() {
  if (portalMode) {
    if (isCaptiveProbe(server.uri())) {
      handleCaptive();
      return;
    }
    sendPortal();
    return;
  }
  server.send(404, "text/plain", "Not found");
}

static void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[ws] client #%u connected\r\n", num);
      break;
    case WStype_DISCONNECTED:
      Serial.printf("[ws] client #%u gone\r\n", num);
      break;
    case WStype_TEXT:
    case WStype_BIN:
      Serial.write(payload, length);
      break;
    default:
      break;
  }
}

static void startPortal() {
  portalMode = true;
  // AP_STA — чтобы сканировать соседние сети, пока поднят setup-AP
  WiFi.mode(WIFI_AP_STA);
  String apSsid = kApSsidPrefix;
  WiFi.softAP(apSsid.c_str());
  delay(100);
  IPAddress ip = WiFi.softAPIP();
  dnsServer.start(kDnsPort, "*", ip);
  WiFi.scanNetworks(true, true);
  Serial.printf("[wifi] portal AP «%s»  http://%s/\r\n", apSsid.c_str(), ip.toString().c_str());
}

static void startStaServices() {
  portalMode = false;
  ArduinoOTA.setHostname(kHostname);
  ArduinoOTA.onStart([]() { Serial.println("[ota] ArduinoOTA start"); });
  ArduinoOTA.onEnd([]() { Serial.println("[ota] ArduinoOTA end"); });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("[ota] ArduinoOTA err %u\r\n", e); });
  ArduinoOTA.begin();
  // mDNS поднимает ArduinoOTA; добавляем http для браузера
  MDNS.addService("http", "tcp", kHttpPort);
  Serial.printf("[mdns] %s.local  (IDE Network Port / HTTP)\r\n", kHostname);
}

static void setupRoutes() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/connect", HTTP_POST, handleConnect);
  server.on("/api/info", HTTP_GET, handleInfo);
  server.on(
      "/update", HTTP_POST,
      []() { handleUpdateDone(); },
      []() { handleUpdate(); });
  // captive probes
  server.on("/generate_204", HTTP_GET, handleCaptive);
  server.on("/gen_204", HTTP_GET, handleCaptive);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptive);
  server.on("/connecttest.txt", HTTP_GET, handleCaptive);
  server.on("/ncsi.txt", HTTP_GET, handleCaptive);
  server.on("/fwlink", HTTP_GET, handleCaptive);
  server.onNotFound(handleNotFound);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\r\n[boot] %s  id=%s\r\n", kHostname, DEVICE_ID_STR);

  prefs.begin("wifi", false);
  savedSsid = prefs.getString("ssid", "");
  savedPass = prefs.getString("pass", "");

  bool connected = false;
  if (savedSsid.length()) {
    Serial.printf("[wifi] try «%s»…\r\n", savedSsid.c_str());
    connected = tryConnectSta(savedSsid, savedPass, kStaTimeoutMs);
  }

  if (connected) {
    Serial.printf("[wifi] connected %s\r\n", WiFi.localIP().toString().c_str());
    startStaServices();
  } else {
    Serial.println("[wifi] no network → captive portal");
    startPortal();
  }

  setupRoutes();
  server.begin();
  webSocket.begin();
  webSocket.onEvent(onWsEvent);
  Serial.printf("[http] :%u  [ws] :%u\r\n", kHttpPort, kWsPort);
}

void loop() {
  if (portalMode) {
    dnsServer.processNextRequest();
  } else {
    ArduinoOTA.handle();
  }
  server.handleClient();
  webSocket.loop();

  // Serial → браузер
  while (Serial.available()) {
    char buf[128];
    size_t n = Serial.readBytes(buf, sizeof(buf));
    if (n) {
      webSocket.broadcastTXT(buf, n);
    }
  }
}
