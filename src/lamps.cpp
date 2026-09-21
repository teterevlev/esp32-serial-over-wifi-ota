#include "lamps.hpp"

#include "app.hpp"

void Lamps::begin() {
  for (int i = 0; i < kOutputPinsCount; i++) {
    on_[i] = false;
  }
  app_.webSocket().begin();
  app_.webSocket().onEvent(onWsEvent);
  // Drop stale browser tabs so broadcastTXT does not block on a dead TCP (default 5s).
  app_.webSocket().enableHeartbeat(15000, 3000, 2);
}

void Lamps::loop() {
  app_.webSocket().loop();
  flushBroadcast();
}

void Lamps::clearAll() {
  for (int i = 0; i < kOutputPinsCount; i++) {
    on_[i] = false;
  }
}

String Lamps::stateJson() const {
  String json = "{\"pins\":[";
  for (int i = 0; i < kOutputPinsCount; i++) {
    if (i) {
      json += ',';
    }
    json += String(kOutputPins[i]);
  }
  json += "],\"state\":[";
  for (int i = 0; i < kOutputPinsCount; i++) {
    if (i) {
      json += ',';
    }
    json += on_[i] ? '1' : '0';
  }
  json += "]}";
  return json;
}

void Lamps::broadcastState() {
  String json = stateJson();
  app_.webSocket().broadcastTXT(json);
}

void Lamps::queueBroadcast() { pendingBroadcast_ = true; }

void Lamps::flushBroadcast() {
  if (!pendingBroadcast_) {
    return;
  }
  pendingBroadcast_ = false;
  broadcastState();
}

bool Lamps::parseIndexArray(const String &body, int *outIdx, int maxOut, int &outCount) const {
  outCount = 0;
  int i = 0;
  const int n = body.length();
  while (i < n && isspace(static_cast<unsigned char>(body[i]))) {
    i++;
  }
  if (i >= n || body[i] != '[') {
    return false;
  }
  i++;
  while (i < n) {
    while (i < n && (isspace(static_cast<unsigned char>(body[i])) || body[i] == ',')) {
      i++;
    }
    if (i < n && body[i] == ']') {
      return true;
    }
    if (i >= n || body[i] < '0' || body[i] > '9') {
      return false;
    }
    int val = 0;
    while (i < n && body[i] >= '0' && body[i] <= '9') {
      val = val * 10 + (body[i] - '0');
      i++;
    }
    if (outCount >= maxOut) {
      return false;
    }
    outIdx[outCount++] = val;
  }
  return false;
}

namespace {

void sendPlain(WebServer &server, int code, const char *body) {
  server.sendHeader("Connection", "close");
  server.send(code, "text/plain", body);
}

}  // namespace

void Lamps::handleSet() {
  WebServer &server = app_.server();
  String body;
  if (server.hasArg("plain")) {
    body = server.arg("plain");
  }
  if (body.length() > kMaxBodySize) {
    sendPlain(server, 400, "Bad Request");
    return;
  }

  int indices[kMaxPinsPerRequest];
  int count = 0;
  if (!parseIndexArray(body, indices, kMaxPinsPerRequest, count) || count == 0) {
    sendPlain(server, 400, "Bad Request");
    return;
  }

  int applied = 0;
  for (int i = 0; i < count; i++) {
    const int idx = indices[i];
    if (idx >= 0 && idx < kOutputPinsCount) {
      on_[idx] = true;
      applied++;
    }
  }
  if (applied == 0) {
    sendPlain(server, 400, "Bad Request");
    return;
  }

  sendPlain(server, 200, "OK");
  queueBroadcast();
}

void Lamps::handleClear() {
  WebServer &server = app_.server();
  clearAll();
  sendPlain(server, 200, "OK");
  queueBroadcast();
}

void Lamps::onWsEvent(uint8_t num, WStype_t type, uint8_t * /*payload*/, size_t /*length*/) {
  App &app = App::instance();
  switch (type) {
    case WStype_CONNECTED: {
      Serial.printf("[ws] client #%u connected\r\n", num);
      String json = app.lamps().stateJson();
      app.webSocket().sendTXT(num, json);
      break;
    }
    case WStype_DISCONNECTED:
      Serial.printf("[ws] client #%u gone\r\n", num);
      break;
    default:
      break;
  }
}
