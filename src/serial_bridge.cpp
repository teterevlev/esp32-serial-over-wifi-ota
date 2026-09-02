#include "serial_bridge.hpp"

#include "app.hpp"

void SerialBridge::startBt() {
  BtStore &store = app_.btStore();
  // Do not disableSSP(): macOS often drops SPP with legacy-only PIN.
  // setPin still helps hosts that use classic PIN (e.g. some Windows + HC-06 style).
  if (serialBt_.begin(store.name())) {
    serialBt_.setPin(store.pin().c_str(), store.pin().length());
    // Non-blocking reads — default Stream timeout (1s) freezes loop/WS/HTTP
    serialBt_.setTimeout(0);
    Serial.printf("[bt] SPP «%s»  pin=%s\r\n", store.name().c_str(), store.pin().c_str());
  } else {
    Serial.println("[bt] start failed");
  }
  sppWasConnected_ = false;
  restartPending_ = false;
}

void SerialBridge::begin() {
  app_.webSocket().begin();
  app_.webSocket().onEvent(onWsEvent);
  startBt();
}

void SerialBridge::applyConfig() {
  serialBt_.end();
  delay(100);
  startBt();
}

void SerialBridge::clearBondsAndRestart() {
  Serial.println("[bt] clearing bonds + restart SPP");
  if (serialBt_.hasClient()) {
    serialBt_.disconnect();
  }
  serialBt_.deleteAllBondedDevices();
  serialBt_.end();
  delay(150);
  sppRestartCount_++;
  lastEvent_ = "clear_bonds";
  startBt();
}

void SerialBridge::restartSpp() {
  Serial.println("[bt] manual SPP restart (bonds kept)");
  restartPending_ = false;
  if (serialBt_.hasClient()) {
    serialBt_.disconnect();
  }
  serialBt_.end();
  delay(100);
  sppRestartCount_++;
  lastEvent_ = "manual_restart";
  sppWasConnected_ = false;
  startBt();
}

void SerialBridge::restartBtAfterDisconnect() {
  // Known BluetoothSerial limitation: after SPP drop, accept() often fails until
  // the stack is restarted (esp. macOS Forget / re-pair).
  Serial.println("[bt] SPP restart after disconnect");
  serialBt_.end();
  delay(80);
  sppRestartCount_++;
  lastEvent_ = "auto_restart";
  startBt();
}

void SerialBridge::noteSppEvent(bool up) {
  if (up) {
    sppUpCount_++;
    lastSppUpMs_ = millis();
    lastEvent_ = "spp_up";
  } else {
    sppDownCount_++;
    lastSppDownMs_ = millis();
    lastEvent_ = "spp_down";
  }
}

void SerialBridge::appendStatusJson(String &json) {
  json += ",\"spp\":";
  json += serialBt_.hasClient() ? "true" : "false";
  json += ",\"bonds\":";
  json += String(serialBt_.getNumberOfBondedDevices());
  json += ",\"spp_up\":";
  json += String(sppUpCount_);
  json += ",\"spp_down\":";
  json += String(sppDownCount_);
  json += ",\"spp_restarts\":";
  json += String(sppRestartCount_);
  json += ",\"last_spp_up_ms\":";
  json += String(lastSppUpMs_);
  json += ",\"last_spp_down_ms\":";
  json += String(lastSppDownMs_);
  json += ",\"uptime_ms\":";
  json += String(millis());
  json += ",\"last_event\":\"";
  json += lastEvent_;
  json += "\"";

  const int n = serialBt_.getNumberOfBondedDevices();
  json += ",\"bond_macs\":[";
  if (n > 0) {
    esp_bd_addr_t list[8];
    const int want = (n < 8) ? n : 8;
    const int got = serialBt_.getBondedDevices(static_cast<uint>(want), list);
    for (int i = 0; i < got; i++) {
      if (i) {
        json += ',';
      }
      char buf[18];
      snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", list[i][0], list[i][1],
               list[i][2], list[i][3], list[i][4], list[i][5]);
      json += '"';
      json += buf;
      json += '"';
    }
  }
  json += ']';
}

void SerialBridge::pauseForOta() {
  restartPending_ = false;
  sppWasConnected_ = false;
  if (serialBt_.hasClient()) {
    serialBt_.disconnect();
  }
  serialBt_.end();
  app_.webSocket().disconnect();
  Serial.println("[bt] paused for HTTP OTA");
}

void SerialBridge::resumeAfterOtaAbort() {
  Serial.println("[bt] resume after aborted OTA");
  startBt();
}

void SerialBridge::loop() {
  app_.webSocket().loop();

  if (restartPending_ && static_cast<int32_t>(millis() - restartAtMs_) >= 0) {
    restartPending_ = false;
    restartBtAfterDisconnect();
    return;
  }

  const bool spp = serialBt_.hasClient();
  if (spp != sppWasConnected_) {
    sppWasConnected_ = spp;
    noteSppEvent(spp);
    Serial.printf("[bt] SPP client %s\r\n", spp ? "connected" : "gone");
    // Visible in the web terminal while debugging Windows pairing / COM open
    char line[64];
    snprintf(line, sizeof(line), "\n[bt] SPP %s\n", spp ? "open" : "closed");
    app_.webSocket().broadcastTXT(line);
    if (!spp) {
      // Defer restart so disconnect callbacks can finish
      restartPending_ = true;
      restartAtMs_ = millis() + 200;
    }
  }

  // Drain RX without blocking (timeout=0).
  // Binary WS frames: Termite/CP1251 (etc.) is not UTF-8; broadcastTXT kills the browser socket.
  while (serialBt_.available() > 0) {
    uint8_t buf[128];
    int n = 0;
    while (n < (int)sizeof(buf) && serialBt_.available() > 0) {
      int c = serialBt_.read();
      if (c < 0) {
        break;
      }
      buf[n++] = static_cast<uint8_t>(c);
    }
    if (n > 0) {
      app_.webSocket().broadcastBIN(buf, static_cast<size_t>(n));
    }
  }
}

void SerialBridge::handleSerialPost() {
  WebServer &server = app_.server();
  String body;
  if (server.hasArg("plain")) {
    body = server.arg("plain");
  } else if (server.hasArg("data")) {
    body = server.arg("data");
  } else if (server.hasArg("text")) {
    body = server.arg("text");
  }
  if (body.isEmpty()) {
    server.send(400, "text/plain", "empty body");
    return;
  }
  if (!serialBt_.hasClient()) {
    server.send(503, "text/plain", "no bt client");
    return;
  }
  serialBt_.write(reinterpret_cast<const uint8_t *>(body.c_str()), body.length());
  server.send(200, "text/plain", "OK");
}

void SerialBridge::writeFromWeb(const uint8_t *data, size_t len) {
  if (serialBt_.hasClient() && len) {
    serialBt_.write(data, len);
  }
}

void SerialBridge::onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  App &app = App::instance();
  switch (type) {
    case WStype_CONNECTED:
      Serial.printf("[ws] client #%u connected\r\n", num);
      break;
    case WStype_DISCONNECTED:
      Serial.printf("[ws] client #%u gone\r\n", num);
      break;
    case WStype_TEXT:
    case WStype_BIN:
      app.serialBridge().writeFromWeb(payload, length);
      break;
    default:
      break;
  }
}
