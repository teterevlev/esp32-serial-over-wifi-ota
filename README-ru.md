# ESP32 Serial по Wifi с загрузкой прошивки по OTA или просто перетаскиванием прошивки в браузер

[English](README.md)

ESP32 веб-терминал последовательного порта с OTA загрузкой и drag-and-drop прошивки. Устройство само подключается к Wi‑Fi (или поднимает точку доступа для настройки). Доступно в сети как `oleg-maket-<id>.local`. Через браузер можно смотреть и писать в Serial и заливать обновления OTA — по проводам после первой прошивки уже не обязательно.

### Ветки

| Ветка | Куда ходит терминал |
|-------|---------------------|
| **`main`** (этот README) | USB UART ↔ веб (`POST /serial`, WebSocket `:81`) |
| **[`hc06`](https://github.com/teterevlev/esp32-serial-over-wifi-ota/tree/hc06)** | Bluetooth Classic SPP (как HC‑06) ↔ веб — те же HTTP/WS эндпоинты; USB только для прошивки и debug-логов |

```bash
git checkout hc06   # мост через Bluetooth SPP
git checkout main   # мост через USB serial
```

![Веб-терминал Serial](doc/img/1_terminal.png)

## 1. Установка Arduino CLI

### macOS

```bash
brew install arduino-cli
```

### Linux

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
```

Бинарник окажется в `./bin`. Добавьте его в `PATH` или установите сразу в нужную папку:

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=~/.local/bin sh
```

Либо через Homebrew, если он есть: `brew install arduino-cli`.

### Windows

**Вариант A — winget:**

```powershell
winget install ArduinoSA.CLI
```

**Вариант B — вручную:** скачайте [MSI или ZIP](https://github.com/arduino/arduino-cli/releases/latest), установите / распакуйте и добавьте папку с `arduino-cli.exe` в `PATH`.

### После установки (все ОС)

```bash
arduino-cli config init
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install WebSockets   # понадобится в этом проекте — см. [п. 8](#8-esp32-serial-over-wifi)
```

## 2. Сборка

Из папки проекта `esp32-serial-over-wifi-ota/`:

```bash
./scripts/build.sh <id>
```

Пример: `./scripts/build.sh 1` → hostname `oleg-maket-1.local`, бинарник `build/esp32-serial-over-wifi-ota-1.bin`.

`<id>` — это токен препроцессора C, а не произвольная строка: подходят числа и простые идентификаторы вроде `21`, `lab`, `desk_2`. Не используйте дефисы (`lab-a` ломает сборку), точки (скрипты OTA считают это хостом), пробелы и другие спецсимволы.

## 3. Прошивка по проводу

```bash
./scripts/upload-serial.sh <порт>
```

Пример: `./scripts/upload-serial.sh /dev/cu.usbserial-0001`.

Сборка и прошивка одним шагом:

```bash
./scripts/run-serial.sh <id> <порт>
```

Пример: `./scripts/run-serial.sh 1 /dev/cu.usbserial-0001`.

## 4. Установка Wi‑Fi

1. Подключитесь к точке доступа `oleg-maket-<id>-setup`.
2. Откроется страница настройки (если нет — зайдите на `http://192.168.4.1/`).
3. Выберите сеть, введите пароль, нажмите «Подключить».
4. Подключитесь обратно к этой Wi‑Fi сети.
5. Откройте `http://oleg-maket-<id>.local/`.

## 5. Загрузка OTA

```bash
./scripts/upload-ota.sh <id>
```

Или по IP/URL:

```bash
./scripts/upload-ota.sh 192.168.1.50 1
./scripts/upload-ota.sh http://oleg-maket-1.local/update 1
```

Если цель — IP/URL, вторым аргументом передайте `<firmware_id>`, чтобы взять нужный `build/esp32-serial-over-wifi-ota-<id>.bin`.

Сборка и OTA одним шагом:

```bash
./scripts/run-ota.sh <id>
./scripts/run-ota.sh <id> 192.168.1.50
```

## 6. Загрузка drag and drop

1. Откройте `http://oleg-maket-<id>.local/`.
2. Меню ☰ → Firmware upload.
3. Перетащите `.bin` из `build/` на экран (или выберите файл).

## 8. ESP32 Serial over Wifi

Все, что вы пишете в Serial на компьютере, будет выводиться в терминал в веб-интерфейсе устройства. И наоборот: введенное в терминал в веб-интерфейсе будет выводиться в Serial.

### По проводу

```bash
./scripts/monitor.sh <порт>
```

Пример: `./scripts/monitor.sh /dev/cu.usbserial-0001`.

Или из папки проекта:

```bash
arduino-cli monitor --port /dev/cu.usbserial-0001 --config baudrate=115200
```

### В веб-интерфейсе

1. Откройте `http://oleg-maket-<id>.local/`.
2. Введите текст в поле внизу.
3. **Send WS** (Enter) — отправка по WebSocket (двусторонне: вывод устройства тоже виден в чате).
4. **Send POST** — разовая запись по HTTP; в чате будет метка `[POST 200]` (или другой код). Ответа из Serial на этом пути нет.
5. Исходящие строки помечаются `[WS]` или `[POST <code>]`.

### Кодировка (известное ограничение)

Сторона браузера — **UTF‑8**. Байты с USB serial уходят на страницу как **WebSocket binary** (не‑UTF‑8 больше не роняет сокет ошибкой декодирования UTF‑8).

Перекодировки CP1251↔UTF‑8 на устройстве **нет**. Терминал Windows (например Termite) в старой кодовой странице будет показывать кракозябры. Для стабильного моста используйте **ASCII** или включите **UTF‑8** в терминале ПК, если умеет. Полноценный мост кодировок пока не делаем.

### HTTP API

Запись в Serial (тело уходит как есть; ответ `OK`, порт не читается):

```bash
curl -X POST --data 'hello' http://oleg-maket-<id>.local/serial
```

Также принимаются form-поля `data` или `text`.

Статус устройства (JSON: host, ip, mode, wifi, rssi, uptime, heap, ws clients, …):

```bash
curl http://oleg-maket-<id>.local/status
```

## 9. Прошивка из Arduino IDE

Можно залить скетч кнопкой Upload (стрелка), без скриптов CLI.

Интерфейс лежит в `web/` (`*.html`, `*.css`, `*.js`). Перед компиляцией их нужно превратить в заголовки `web/generated/*.html.h` (и `.css.h` / `.js.h`):

```bash
./scripts/embed-web.sh          # macOS / Linux
scripts\embed-web.bat           # Windows
```

`./scripts/build.sh` вызывает embed автоматически. В Arduino IDE генерации нет — используйте уже лежащие в репозитории `web/generated/*`, либо сначала запустите `embed-web`, если правили файлы в `web/`.

### По проводу (USB)

1. При необходимости обновите UI: `./scripts/embed-web.sh` (или `.bat`).
2. Откройте папку `esp32-serial-over-wifi-ota` в Arduino IDE (чтобы открылся `esp32-serial-over-wifi-ota.ino`).
3. Установите библиотеку **WebSockets** (Sketch → Include Library → Manage Libraries), если ещё не стояла — см. [п. 1](#1-установка-arduino-cli).
4. Board: **ESP32 Dev Module** (или совместимая ESP32).
5. Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA)**.
6. Port: ваш USB-serial (например `/dev/cu.usbserial-0001`).
7. Нажмите Upload (→).

`DEVICE_ID` через IDE не задаётся — будет `1` (`oleg-maket-1.local`). Другой id — через `./scripts/build.sh <id>` и загрузку скриптом.

### По Wi‑Fi (Network Port)

Нужна уже хотя бы одна успешная прошивка по USB и настроенный Wi‑Fi ([п. 4](#4-установка-wifi)). После подключения к сети устройство появляется в IDE как сетевой порт.

1. При необходимости: `./scripts/embed-web.sh` (если меняли `web/`).
2. Компьютер и ESP32 в одной Wi‑Fi сети.
3. Tools → Port → выберите порт вида **`oleg-maket-1 at 192.168.x.x`** (не USB).
4. Board и Partition Scheme — как при прошивке по проводу.
5. Нажмите Upload (→).

Если сетевого порта нет: подождите несколько секунд, проверьте `http://oleg-maket-1.local/`, в Serial должно быть `mdns` / `ArduinoOTA`. Иногда помогает закрыть и снова открыть меню Port.
