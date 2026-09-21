# ESP32 Serial over Wi‑Fi

[Русский](README-ru.md)

ESP32 web UI with 100 lamps, OTA, and drag-and-drop firmware upload. The device joins Wi‑Fi on its own (or starts an access point for setup). It is reachable as `oleg-maket-<id>.local`. From the browser you can turn lamps on and off with command JSON and flash updates — after the first wired flash, a cable is optional.

![Lamps web UI](doc/img/1_terminal.png)

## 1. Install Arduino CLI

### macOS

```bash
brew install arduino-cli
```

### Linux

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh
```

The binary lands in `./bin`. Add it to `PATH`, or install into a folder already on your PATH:

```bash
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | BINDIR=~/.local/bin sh
```

Or via Homebrew if available: `brew install arduino-cli`.

### Windows

**Option A — winget:**

```powershell
winget install ArduinoSA.CLI
```

**Option B — manual:** download the [MSI or ZIP](https://github.com/arduino/arduino-cli/releases/latest), install / extract, and add the folder with `arduino-cli.exe` to `PATH`.

### After install (all OS)

```bash
arduino-cli config init
arduino-cli core update-index
arduino-cli core install esp32:esp32
arduino-cli lib install WebSockets   # required by this project — see [§ 8](#8-lamps-and-command-json)
```

## 2. Build

From the project folder `esp32-serial-over-wifi-ota/`:

```bash
./scripts/build.sh <id>
```

Example: `./scripts/build.sh 1` → hostname `oleg-maket-1.local`, binary `build/esp32-serial-over-wifi-ota-1.bin`.

`<id>` is a C preprocessor token (not an arbitrary string): numbers and simple identifiers like `21`, `lab`, `desk_2` work. Avoid hyphens (`lab-a` breaks the build), dots (OTA scripts treat them as a host), spaces, and other special characters.

## 3. Flash over USB

```bash
./scripts/upload-serial.sh <port>
```

Example: `./scripts/upload-serial.sh /dev/cu.usbserial-0001`.

Build and flash in one step:

```bash
./scripts/run-serial.sh <id> <port>
```

Example: `./scripts/run-serial.sh 1 /dev/cu.usbserial-0001`.

## 4. Wi‑Fi setup

1. Join the access point `oleg-maket-<id>-setup`.
2. The captive portal should open (if not, go to `http://192.168.4.1/`).
3. Pick a network, enter the password, tap Connect.
4. Rejoin that Wi‑Fi network on your computer/phone.
5. Open `http://oleg-maket-<id>.local/`.

## 5. OTA upload

```bash
./scripts/upload-ota.sh <id>
```

Or by IP/URL:

```bash
./scripts/upload-ota.sh 192.168.1.50 1
./scripts/upload-ota.sh http://oleg-maket-1.local/update 1
```

When the target is an IP/URL, pass `<firmware_id>` as the second argument so the matching `build/esp32-serial-over-wifi-ota-<id>.bin` is used.

Build and OTA in one step:

```bash
./scripts/run-ota.sh <id>
./scripts/run-ota.sh <id> 192.168.1.50
```

## 6. Drag-and-drop upload

1. Open `http://oleg-maket-<id>.local/`.
2. Menu ☰ → Firmware upload.
3. Drop a `.bin` from `build/` onto the screen (or choose a file).

## 8. Lamps and command JSON

The web UI shows 100 lamps indexed **0–99**. State is on-screen for now (an addressable strip comes later). A command is a JSON array of groups:

- if `"color"` is set — those lamps turn **on** with that color: an RGB integer (`16750848`) or an HTML string (`"#ff9900"`);
- if `"color"` is omitted — those lamps turn **off**;
- groups apply in order; a repeated index keeps the last group;
- indices outside 0–99 are skipped.

```json
[
  {
    "color": 16750848,
    "leds": [1, 15, 99]
  },
  {
    "color": "#ff0000",
    "leds": [20, 21]
  },
  {
    "leds": [33, 42]
  }
]
```

This turns on 1, 15, 99 with `16750848` (`#ff9900`), 20 and 21 with `"#ff0000"`, and turns off 33 and 42.

### In the web UI

1. Open `http://oleg-maket-<id>.local/`.
2. Paste JSON into the form at the bottom and click **Send** (`POST /set`).
3. **Clear all** turns every lamp off (`POST /clear`).
4. Other open tabs update over WebSocket (same JSON).

### HTTP API

```bash
curl -X POST http://oleg-maket-<id>.local/set \
  -H 'Content-Type: application/json' \
  --data '[{"color":16750848,"leds":[1,15,99]},{"leds":[33,42]}]'
```

Turn everything off:

```bash
curl -X POST http://oleg-maket-<id>.local/clear
```

The same JSON can be sent as text on WebSocket `:81`.

Device status (JSON: host, ip, mode, wifi, rssi, uptime, heap, ws clients, …):

```bash
curl http://oleg-maket-<id>.local/status
```

Snapshot of lamps that are on (same command format in the `leds` field):

```bash
curl http://oleg-maket-<id>.local/api/info
```

## 9. Flashing from Arduino IDE

You can flash with the Upload button (arrow), without the CLI scripts.

The UI lives in `web/` (`*.html`, `*.css`, `*.js`). Before compile it must be turned into headers under `web/generated/*.html.h` (and `.css.h` / `.js.h`):

```bash
./scripts/embed-web.sh          # macOS / Linux
scripts\embed-web.bat           # Windows
```

`./scripts/build.sh` runs embed automatically. Arduino IDE does not — use the committed `web/generated/*` files, or run `embed-web` first if you edited `web/`.

### Over USB

1. If needed, refresh the UI: `./scripts/embed-web.sh` (or `.bat`).
2. Open the `esp32-serial-over-wifi-ota` folder in Arduino IDE (so `esp32-serial-over-wifi-ota.ino` opens).
3. Install the **WebSockets** library (Sketch → Include Library → Manage Libraries) if missing — see [§ 1](#1-install-arduino-cli).
4. Board: **ESP32 Dev Module** (or a compatible ESP32 board).
5. Partition Scheme: **Minimal SPIFFS (1.9MB APP with OTA)**.
6. Port: your USB-serial device (e.g. `/dev/cu.usbserial-0001`).
7. Click Upload (→).

`DEVICE_ID` is not set via the IDE — it defaults to `1` (`oleg-maket-1.local`). For another id use `./scripts/build.sh <id>` and the upload scripts.

### Over Wi‑Fi (Network Port)

You need at least one successful USB flash and configured Wi‑Fi ([§ 4](#4-wifi-setup)). After joining the network, the device shows up in the IDE as a network port.

1. If needed: `./scripts/embed-web.sh` (after changing `web/`).
2. Computer and ESP32 on the same Wi‑Fi.
3. Tools → Port → pick a port like **`oleg-maket-1 at 192.168.x.x`** (not USB).
4. Board and Partition Scheme — same as USB flash.
5. Click Upload (→).

If the network port is missing: wait a few seconds, check `http://oleg-maket-1.local/`, and look for `mdns` / `ArduinoOTA` on Serial. Reopening the Port menu sometimes helps.
