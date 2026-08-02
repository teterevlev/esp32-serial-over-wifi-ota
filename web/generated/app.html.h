#pragma once
#include <Arduino.h>
// Generated from web/app.html — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char APP_HTML[] PROGMEM = R"webasset(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>oleg-maket</title>
<link rel="stylesheet" href="/app.css">
</head>
<body>
<header>
  <div>
    <h1 id="title">oleg-maket</h1>
    <div class="meta"><span class="dot" id="dot"></span><span id="wsstate">WebSocket…</span>
      · IP <span id="ip">—</span></div>
  </div>
  <div class="hdr-actions">
    <button class="ghost" id="clr" type="button">Clear</button>
    <nav class="nav" aria-label="Sections">
      <button class="ghost nav-burger" type="button" aria-label="Menu">☰</button>
      <div class="nav-menu">
        <button type="button" data-view="serial">Serial</button>
        <button type="button" data-view="ota">Firmware upload</button>
        <button type="button" data-view="nets">Saved networks</button>
      </div>
    </nav>
  </div>
</header>
<pre id="term"></pre>
<footer>
  <div class="row">
    <input id="cmd" placeholder="send to Serial…" autocomplete="off" spellcheck="false">
    <button id="sendWs" type="button">Send WS</button>
    <button class="ghost" id="sendPost" type="button">Send POST</button>
  </div>
  <div class="foot-meta">
    <span class="ver" id="ver">…</span>
    <a class="gh" href="https://github.com/teterevlev/esp32-serial-over-wifi-ota" target="_blank" rel="noopener">github.com/teterevlev/esp32-serial-over-wifi-ota</a>
  </div>
</footer>

<div class="overlay" id="panelOta">
  <div class="overlay-bar">
    <h2>Firmware upload</h2>
    <nav class="nav" aria-label="Sections">
      <button class="ghost nav-burger" type="button" aria-label="Menu">☰</button>
      <div class="nav-menu">
        <button type="button" data-view="serial">Serial</button>
        <button type="button" data-view="ota">Firmware upload</button>
        <button type="button" data-view="nets">Saved networks</button>
      </div>
    </nav>
  </div>
  <div class="overlay-body">
    <div id="drop">
      <div class="drop-idle" id="dropIdle">
        <strong>Drop a .bin here</strong>
        <span>or
          <label style="color:var(--acc);cursor:pointer;text-decoration:underline">
            choose a file<input id="file" type="file" accept=".bin,application/octet-stream" hidden>
          </label>
        </span>
      </div>
      <div class="drop-busy" id="dropBusy" hidden>
        <div class="spinner" aria-hidden="true"></div>
        <strong id="busyTitle">Uploading firmware…</strong>
        <div class="progress"><div class="progress-bar" id="progressBar"></div></div>
        <span id="busyDetail"></span>
      </div>
    </div>
    <div id="status"></div>
  </div>
</div>

<div class="overlay" id="panelNets">
  <div class="overlay-bar">
    <h2>Saved networks</h2>
    <nav class="nav" aria-label="Sections">
      <button class="ghost nav-burger" type="button" aria-label="Menu">☰</button>
      <div class="nav-menu">
        <button type="button" data-view="serial">Serial</button>
        <button type="button" data-view="ota">Firmware upload</button>
        <button type="button" data-view="nets">Saved networks</button>
      </div>
    </nav>
  </div>
  <div class="overlay-body">
    <div class="net-list" id="netList"><div class="empty">Loading…</div></div>
  </div>
</div>

<script src="/app.js"></script>
</body>
</html>
)webasset";
