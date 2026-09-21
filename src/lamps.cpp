#include "lamps.hpp"

#include <cstring>

#include "app.hpp"

namespace {

void skipWs(const String &s, int &i) {
  while (i < static_cast<int>(s.length()) && isspace(static_cast<unsigned char>(s[i]))) {
    i++;
  }
}

bool expect(const String &s, int &i, char c) {
  skipWs(s, i);
  if (i >= static_cast<int>(s.length()) || s[i] != c) {
    return false;
  }
  i++;
  return true;
}

bool parseString(const String &s, int &i, String &out) {
  skipWs(s, i);
  if (i >= static_cast<int>(s.length()) || s[i] != '"') {
    return false;
  }
  i++;
  out = "";
  while (i < static_cast<int>(s.length())) {
    char ch = s[i++];
    if (ch == '\\') {
      if (i >= static_cast<int>(s.length())) {
        return false;
      }
      out += s[i++];
      continue;
    }
    if (ch == '"') {
      return true;
    }
    out += ch;
  }
  return false;
}

bool parseU32(const String &s, int &i, uint32_t &out) {
  skipWs(s, i);
  if (i >= static_cast<int>(s.length()) || s[i] < '0' || s[i] > '9') {
    return false;
  }
  uint32_t v = 0;
  while (i < static_cast<int>(s.length()) && s[i] >= '0' && s[i] <= '9') {
    const uint32_t d = static_cast<uint32_t>(s[i] - '0');
    if (v > (0xFFFFFFFFu - d) / 10u) {
      return false;
    }
    v = v * 10u + d;
    i++;
  }
  out = v;
  return true;
}

int hexNibble(char c) {
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

bool parseHtmlRgb(const String &hex, uint32_t &out) {
  if (hex.length() != 7 || hex[0] != '#') {
    return false;
  }
  uint32_t v = 0;
  for (int n = 1; n < 7; n++) {
    const int nib = hexNibble(hex[n]);
    if (nib < 0) {
      return false;
    }
    v = (v << 4) | static_cast<uint32_t>(nib);
  }
  out = v;
  return true;
}

bool parseColor(const String &s, int &i, uint32_t &out) {
  skipWs(s, i);
  if (i >= static_cast<int>(s.length())) {
    return false;
  }
  if (s[i] == '"') {
    String hex;
    if (!parseString(s, i, hex)) {
      return false;
    }
    return parseHtmlRgb(hex, out);
  }
  return parseU32(s, i, out);
}

bool skipValue(const String &s, int &i);

bool skipLiteral(const String &s, int &i, const char *lit) {
  skipWs(s, i);
  const int n = static_cast<int>(strlen(lit));
  if (i + n > static_cast<int>(s.length())) {
    return false;
  }
  for (int k = 0; k < n; k++) {
    if (s[i + k] != lit[k]) {
      return false;
    }
  }
  const int after = i + n;
  if (after < static_cast<int>(s.length())) {
    const unsigned char next = static_cast<unsigned char>(s[after]);
    if (isalnum(next) || next == '_') {
      return false;
    }
  }
  i = after;
  return true;
}

bool skipNumber(const String &s, int &i) {
  skipWs(s, i);
  if (i < static_cast<int>(s.length()) && (s[i] == '-' || s[i] == '+')) {
    i++;
  }
  bool any = false;
  while (i < static_cast<int>(s.length()) && s[i] >= '0' && s[i] <= '9') {
    i++;
    any = true;
  }
  if (i < static_cast<int>(s.length()) && s[i] == '.') {
    i++;
    while (i < static_cast<int>(s.length()) && s[i] >= '0' && s[i] <= '9') {
      i++;
      any = true;
    }
  }
  if (i < static_cast<int>(s.length()) && (s[i] == 'e' || s[i] == 'E')) {
    i++;
    if (i < static_cast<int>(s.length()) && (s[i] == '-' || s[i] == '+')) {
      i++;
    }
    while (i < static_cast<int>(s.length()) && s[i] >= '0' && s[i] <= '9') {
      i++;
    }
  }
  return any;
}

bool skipObject(const String &s, int &i) {
  if (!expect(s, i, '{')) {
    return false;
  }
  skipWs(s, i);
  if (i < static_cast<int>(s.length()) && s[i] == '}') {
    i++;
    return true;
  }
  for (;;) {
    String key;
    if (!parseString(s, i, key)) {
      return false;
    }
    if (!expect(s, i, ':')) {
      return false;
    }
    if (!skipValue(s, i)) {
      return false;
    }
    skipWs(s, i);
    if (i >= static_cast<int>(s.length())) {
      return false;
    }
    if (s[i] == ',') {
      i++;
      continue;
    }
    if (s[i] == '}') {
      i++;
      return true;
    }
    return false;
  }
}

bool skipArray(const String &s, int &i) {
  if (!expect(s, i, '[')) {
    return false;
  }
  skipWs(s, i);
  if (i < static_cast<int>(s.length()) && s[i] == ']') {
    i++;
    return true;
  }
  for (;;) {
    if (!skipValue(s, i)) {
      return false;
    }
    skipWs(s, i);
    if (i >= static_cast<int>(s.length())) {
      return false;
    }
    if (s[i] == ',') {
      i++;
      continue;
    }
    if (s[i] == ']') {
      i++;
      return true;
    }
    return false;
  }
}

bool skipValue(const String &s, int &i) {
  skipWs(s, i);
  if (i >= static_cast<int>(s.length())) {
    return false;
  }
  const char c = s[i];
  if (c == '"') {
    String tmp;
    return parseString(s, i, tmp);
  }
  if (c == '{') {
    return skipObject(s, i);
  }
  if (c == '[') {
    return skipArray(s, i);
  }
  if (c == 't') {
    return skipLiteral(s, i, "true");
  }
  if (c == 'f') {
    return skipLiteral(s, i, "false");
  }
  if (c == 'n') {
    return skipLiteral(s, i, "null");
  }
  return skipNumber(s, i);
}

bool parseLedsArray(const String &s, int &i, int *outIdx, int &outCount) {
  outCount = 0;
  if (!expect(s, i, '[')) {
    return false;
  }
  skipWs(s, i);
  if (i < static_cast<int>(s.length()) && s[i] == ']') {
    i++;
    return true;
  }
  for (;;) {
    uint32_t v = 0;
    if (!parseU32(s, i, v)) {
      return false;
    }
    if (outCount >= kLedCount) {
      return false;
    }
    outIdx[outCount++] = static_cast<int>(v);
    skipWs(s, i);
    if (i >= static_cast<int>(s.length())) {
      return false;
    }
    if (s[i] == ',') {
      i++;
      continue;
    }
    if (s[i] == ']') {
      i++;
      return true;
    }
    return false;
  }
}

}  // namespace

void Lamps::begin() {
  clearAll();
  syncHardware();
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
  for (int i = 0; i < kLedCount; i++) {
    on_[i] = false;
    color_[i] = 0;
  }
}

void Lamps::syncHardware() {
  // Addressable strip will be driven from on_[] / color_[] later.
}

void Lamps::broadcastJson(const String &json) {
  if (!json.length()) {
    return;
  }
  String payload = json;
  app_.webSocket().broadcastTXT(payload);
}

void Lamps::queueBroadcast(const String &json) { pendingWs_ = json; }

void Lamps::flushBroadcast() {
  if (!pendingWs_.length()) {
    return;
  }
  String json = pendingWs_;
  pendingWs_ = "";
  broadcastJson(json);
}

String Lamps::commandSnapshotJson() const {
  bool used[kLedCount] = {};
  String json = "[";
  bool firstGroup = true;
  for (int i = 0; i < kLedCount; i++) {
    if (!on_[i] || used[i]) {
      continue;
    }
    const uint32_t col = color_[i];
    if (!firstGroup) {
      json += ',';
    }
    firstGroup = false;
    json += "{\"color\":";
    json += String(col);
    json += ",\"leds\":[";
    bool firstLed = true;
    for (int j = i; j < kLedCount; j++) {
      if (on_[j] && color_[j] == col) {
        used[j] = true;
        if (!firstLed) {
          json += ',';
        }
        firstLed = false;
        json += String(j);
      }
    }
    json += "]}";
  }
  json += "]";
  return json;
}

String Lamps::stateJson() const { return String("{\"leds\":") + commandSnapshotJson() + "}"; }

String Lamps::allOffCommandJson() const {
  String json = "[{\"leds\":[";
  for (int i = 0; i < kLedCount; i++) {
    if (i) {
      json += ',';
    }
    json += String(i);
  }
  json += "]}]";
  return json;
}

bool Lamps::applyCommand(const String &json) {
  bool onTmp[kLedCount];
  uint32_t colorTmp[kLedCount];
  memcpy(onTmp, on_, sizeof(onTmp));
  memcpy(colorTmp, color_, sizeof(colorTmp));

  int i = 0;
  skipWs(json, i);
  if (i + 2 < static_cast<int>(json.length()) && static_cast<uint8_t>(json[i]) == 0xEF &&
      static_cast<uint8_t>(json[i + 1]) == 0xBB && static_cast<uint8_t>(json[i + 2]) == 0xBF) {
    i += 3;
  }

  if (!expect(json, i, '[')) {
    return false;
  }
  skipWs(json, i);
  if (i < static_cast<int>(json.length()) && json[i] == ']') {
    i++;
    skipWs(json, i);
    return i == static_cast<int>(json.length());
  }

  for (;;) {
    if (!expect(json, i, '{')) {
      return false;
    }
    bool hasColor = false;
    bool sawLeds = false;
    uint32_t color = 0;
    int leds[kLedCount];
    int nLeds = 0;

    skipWs(json, i);
    if (i < static_cast<int>(json.length()) && json[i] == '}') {
      return false;
    }

    for (;;) {
      String key;
      if (!parseString(json, i, key)) {
        return false;
      }
      if (!expect(json, i, ':')) {
        return false;
      }
      if (key == "color") {
        if (!parseColor(json, i, color)) {
          return false;
        }
        hasColor = true;
      } else if (key == "leds") {
        if (!parseLedsArray(json, i, leds, nLeds)) {
          return false;
        }
        sawLeds = true;
      } else if (!skipValue(json, i)) {
        return false;
      }
      skipWs(json, i);
      if (i >= static_cast<int>(json.length())) {
        return false;
      }
      if (json[i] == ',') {
        i++;
        continue;
      }
      if (json[i] == '}') {
        i++;
        break;
      }
      return false;
    }

    if (!sawLeds) {
      return false;
    }
    for (int k = 0; k < nLeds; k++) {
      const int idx = leds[k];
      if (idx < 0 || idx >= kLedCount) {
        continue;
      }
      if (hasColor) {
        onTmp[idx] = true;
        colorTmp[idx] = color;
      } else {
        onTmp[idx] = false;
      }
    }

    skipWs(json, i);
    if (i >= static_cast<int>(json.length())) {
      return false;
    }
    if (json[i] == ',') {
      i++;
      continue;
    }
    if (json[i] == ']') {
      i++;
      break;
    }
    return false;
  }

  skipWs(json, i);
  if (i != static_cast<int>(json.length())) {
    return false;
  }

  memcpy(on_, onTmp, sizeof(on_));
  memcpy(color_, colorTmp, sizeof(color_));
  syncHardware();
  return true;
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
  if (!applyCommand(body)) {
    sendPlain(server, 400, "Bad Request");
    return;
  }
  sendPlain(server, 200, "OK");
  queueBroadcast(body);
}

void Lamps::handleClear() {
  WebServer &server = app_.server();
  clearAll();
  syncHardware();
  sendPlain(server, 200, "OK");
  queueBroadcast(allOffCommandJson());
}

void Lamps::onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
  App &app = App::instance();
  switch (type) {
    case WStype_CONNECTED: {
      Serial.printf("[ws] client #%u connected\r\n", num);
      String snapshot = app.lamps().commandSnapshotJson();
      app.webSocket().sendTXT(num, snapshot);
      break;
    }
    case WStype_DISCONNECTED:
      Serial.printf("[ws] client #%u gone\r\n", num);
      break;
    case WStype_TEXT: {
      String json;
      json.reserve(length + 1);
      for (size_t n = 0; n < length; n++) {
        json += static_cast<char>(payload[n]);
      }
      if (app.lamps().applyCommand(json)) {
        app.webSocket().broadcastTXT(json);
      }
      break;
    }
    default:
      break;
  }
}
