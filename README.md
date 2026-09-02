# ESP32 Serial over Wi‑Fi

[Русский](README-ru.md)

ESP32 web Serial terminal over **Bluetooth Classic SPP** (HC‑06 style), with OTA and drag-and-drop firmware upload. The device joins Wi‑Fi on its own (or starts an access point for setup). It is reachable as `oleg-maket-<id>.local`. From the browser you can read/write the BT serial stream (`POST /serial`, WebSocket `:81`) and flash updates — after the first wired flash, a cable is optional.

![Web Serial terminal](doc/img/1_terminal.png)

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
arduino-cli lib install WebSockets   # required by this project — see [§ 8](#8-esp32-serial-over-wifi)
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

## 8. Bluetooth Serial over Wi‑Fi

The web terminal and HTTP API use the **same endpoints as before** (`POST /serial`, WebSocket `:81`), but data goes to **Bluetooth Classic SPP** (HC‑06 style), not the USB UART. Windows/macOS/Linux pair with the ESP32 as a normal Bluetooth serial device (COM ports). The browser talks to the ESP32 over Wi‑Fi; it does not open your PC’s COM port.

**Defaults:** name `HC-06`, PIN `1234` (stored in NVS). Requires a classic **ESP32** board (not ESP32-S2/C3).

### In the web UI

1. Open `http://oleg-maket-<id>.local/`.
2. Header shows **BT: connected** / **BT: offline** (SPP client, not Wi‑Fi).
3. Settings bar: **Name**, **PIN**, **Save** (stored in NVS; SPP restarts).
4. Type in the field at the bottom.
5. **Send WS** (Enter) — bidirectional stream over WebSocket `:81` (browser ↔ ESP32 ↔ SPP client).
6. **Send POST** — one-shot write via `POST /serial`; returns `503` if no SPP client is connected.

### Character encoding (known limitation)

The browser side is **UTF‑8**. Bytes from the SPP client are forwarded to the page as **WebSocket binary** (so non‑UTF‑8 input no longer kills the socket with a UTF‑8 decode error).

There is **no** on-device CP1251↔UTF‑8 conversion. A Windows terminal (e.g. Termite) that still uses a legacy code page will show mojibake either way; Cyrillic can also stress Classic BT + Wi‑Fi enough that the device briefly stops answering HTTP. For reliable bridging, stick to **ASCII**, or set the PC terminal to **UTF‑8** if it supports that. Full charset bridging is out of scope for now.

### HTTP API

Write to Bluetooth SPP (body is written as-is; response is `OK`):

```bash
curl -X POST --data 'hello' http://oleg-maket-<id>.local/serial
```

Also accepts form fields `data` or `text`.

Bluetooth settings (name, PIN; restarts SPP after save):

```bash
curl http://oleg-maket-<id>.local/api/bt
curl -X POST -H 'Content-Type: application/json' \
  -d '{"name":"HC-06","pin":"1234"}' http://oleg-maket-<id>.local/api/bt
```

Device status (JSON: host, ip, mode, wifi, rssi, uptime, heap, ws clients, …):

```bash
curl http://oleg-maket-<id>.local/status
```

### USB cable

USB is used to **flash firmware** (`upload-serial.sh`, Arduino IDE Upload) and for **debug logs** (`monitor.sh` / `Serial.printf`). It is not the data path for the web terminal.

```bash
./scripts/monitor.sh /dev/cu.usbserial-0001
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
