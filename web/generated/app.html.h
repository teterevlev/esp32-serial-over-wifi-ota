#pragma once
#include <Arduino.h>
// Generated from web/app.html — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char APP_HTML[] PROGMEM = R"webasset(
<!DOCTYPE html>
<html lang="ru">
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
    <button class="ghost" id="clr" type="button">Очистить</button>
    <nav class="nav" aria-label="Разделы">
      <button class="ghost nav-burger" type="button" aria-label="Меню">☰</button>
      <div class="nav-menu">
        <button type="button" data-view="serial">Serial</button>
        <button type="button" data-view="ota">Загрузка прошивки</button>
        <button type="button" data-view="nets">Сохранённые сети</button>
      </div>
    </nav>
  </div>
</header>
<pre id="term"></pre>
<footer>
  <div class="row">
    <input id="cmd" placeholder="отправить в Serial…" autocomplete="off" spellcheck="false">
    <button id="send" type="button">↵</button>
  </div>
  <a class="gh" href="https://github.com/teterevlev/esp32-serial-over-wifi-ota" target="_blank" rel="noopener">github.com/teterevlev/esp32-serial-over-wifi-ota</a>
</footer>

<div class="overlay" id="panelOta">
  <div class="overlay-bar">
    <h2>Загрузка прошивки</h2>
    <nav class="nav" aria-label="Разделы">
      <button class="ghost nav-burger" type="button" aria-label="Меню">☰</button>
      <div class="nav-menu">
        <button type="button" data-view="serial">Serial</button>
        <button type="button" data-view="ota">Загрузка прошивки</button>
        <button type="button" data-view="nets">Сохранённые сети</button>
      </div>
    </nav>
  </div>
  <div class="overlay-body">
    <div id="drop">
      <div class="drop-idle" id="dropIdle">
        <strong>Перетащите .bin сюда</strong>
        <span>или
          <label style="color:var(--acc);cursor:pointer;text-decoration:underline">
            выберите файл<input id="file" type="file" accept=".bin,application/octet-stream" hidden>
          </label>
        </span>
      </div>
      <div class="drop-busy" id="dropBusy" hidden>
        <div class="spinner" aria-hidden="true"></div>
        <strong id="busyTitle">Загрузка прошивки…</strong>
        <div class="progress"><div class="progress-bar" id="progressBar"></div></div>
        <span id="busyDetail"></span>
      </div>
    </div>
    <div id="status"></div>
  </div>
</div>

<div class="overlay" id="panelNets">
  <div class="overlay-bar">
    <h2>Сохранённые сети</h2>
    <nav class="nav" aria-label="Разделы">
      <button class="ghost nav-burger" type="button" aria-label="Меню">☰</button>
      <div class="nav-menu">
        <button type="button" data-view="serial">Serial</button>
        <button type="button" data-view="ota">Загрузка прошивки</button>
        <button type="button" data-view="nets">Сохранённые сети</button>
      </div>
    </nav>
  </div>
  <div class="overlay-body">
    <div class="net-list" id="netList"><div class="empty">Загрузка…</div></div>
  </div>
</div>

<script src="/app.js"></script>
</body>
</html>
)webasset";
