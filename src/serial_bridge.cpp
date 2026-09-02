#include "serial_bridge.hpp"

#include "app.hpp"

void SerialBridge::begin() {
  app_.webSocket().begin();
  app_.webSocket().onEvent(onWsEvent);
}

void SerialBridge::loop() {
  app_.webSocket().loop();

  // Serial → browser as binary WS frames: legacy code pages / binary are not
  // UTF-8; broadcastTXT makes the browser close the socket.
  while (Serial.available()) {
    uint8_t buf[128];
    size_t n = Serial.readBytes(buf, sizeof(buf));
    if (n) {
      app_.webSocket().broadcastBIN(buf, n);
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
  Serial.write(reinterpret_cast<const uint8_t *>(body.c_str()), body.length());
  server.send(200, "text/plain", "OK");
}

void SerialBridge::onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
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
