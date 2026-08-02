#pragma once
#include <Arduino.h>
// Generated from web/portal.html — do not edit by hand
// Re-run: scripts/embed-web.sh  (or scripts\embed-web.bat)
static const char PORTAL_HTML[] PROGMEM = R"webasset(
<!DOCTYPE html>
<html lang="ru">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wi‑Fi — oleg-maket</title>

  <link rel="stylesheet" href="/portal.css">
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
  <a class="gh" href="https://github.com/teterevlev/esp32-serial-over-wifi-ota" target="_blank" rel="noopener">github.com/teterevlev/esp32-serial-over-wifi-ota</a>
</div>

<script src="/portal.js"></script>
</body>
</html>
)webasset";
