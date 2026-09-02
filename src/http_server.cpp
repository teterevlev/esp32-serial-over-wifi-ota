#include "http_server.hpp"

#include <WiFi.h>
#include <esp_mac.h>

#include "app.hpp"
#include "config.hpp"
#include "json_util.hpp"

#include "web/generated/app.css.h"
#include "web/generated/app.html.h"
#include "web/generated/app.js.h"
#include "web/generated/portal.css.h"
#include "web/generated/portal.html.h"
#include "web/generated/portal.js.h"

void HttpServer::begin() {
  setupRoutes();
  app_.server().begin();
}

void HttpServer::loop() { app_.server().handleClient(); }

bool HttpServer::isCaptiveProbe(const String &uri) {
  return uri == "/generate_204" || uri == "/gen_204" || uri == "/hotspot-detect.html" ||
         uri == "/library/test/success.html" || uri == "/connecttest.txt" || uri == "/ncsi.txt" ||
         uri == "/fwlink" || uri == "/redirect" || uri == "/canonical.html" || uri == "/success.txt";
}

void HttpServer::sendPortal() {
  WebServer &server = app_.server();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", PORTAL_HTML);
}

void HttpServer::sendApp() {
  WebServer &server = app_.server();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", APP_HTML);
}

void HttpServer::sendPortalCss() {
  WebServer &server = app_.server();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/css", PORTAL_CSS);
}

void HttpServer::sendPortalJs() {
  WebServer &server = app_.server();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "application/javascript", PORTAL_JS);
}

void HttpServer::sendAppCss() {
  WebServer &server = app_.server();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/css", APP_CSS);
}

void HttpServer::sendAppJs() {
  WebServer &server = app_.server();
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "application/javascript", APP_JS);
}

void HttpServer::appendJsonStr(String &json, const String &s) {
  for (size_t i = 0; i < s.length(); i++) {
    char c = s[i];
    if (c == '"' || c == '\\') {
      json += '\\';
    }
    json += c;
  }
}

String HttpServer::btMacString() {
  uint8_t mac[6];
  esp_read_mac(mac, ESP_MAC_BT);
  char buf[18];
  snprintf(buf, sizeof(buf), "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3],
           mac[4], mac[5]);
  return String(buf);
}

void HttpServer::handleRoot() {
  if (app_.portalMode()) {
    sendPortal();
  } else {
    sendApp();
  }
}

void HttpServer::handleCaptive() {
  WebServer &server = app_.server();
  if (app_.portalMode()) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(200, "text/plain", "OK");
  }
}

void HttpServer::handleScan() {
  WebServer &server = app_.server();
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) {
    server.send(200, "application/json", "[]");
    return;
  }
  if (n < 0) {
    WiFi.scanNetworks(true, true);
    server.send(200, "application/json", "[]");
    return;
  }

  String json = "[";
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) {
      continue;
    }
    bool betterExists = false;
    for (int j = 0; j < n; j++) {
      if (j != i && WiFi.SSID(j) == ssid && WiFi.RSSI(j) > WiFi.RSSI(i)) {
        betterExists = true;
        break;
      }
    }
    if (betterExists) {
      continue;
    }
    if (json.length() > 1) {
      json += ",";
    }
    json += "{\"ssid\":\"";
    for (size_t c = 0; c < ssid.length(); c++) {
      char ch = ssid[c];
      if (ch == '"' || ch == '\\') {
        json += '\\';
      }
      json += ch;
    }
    json += "\",\"rssi\":";
    json += String(WiFi.RSSI(i));
    json += ",\"open\":";
    json += (WiFi.encryptionType(i) == WIFI_AUTH_OPEN) ? "true" : "false";
    json += "}";
  }
  json += "]";
  WiFi.scanDelete();
  WiFi.scanNetworks(true, true);
  server.send(200, "application/json", json);
}

void HttpServer::handleConnect() {
  WebServer &server = app_.server();
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing body\"}");
    return;
  }
  String body = server.arg("plain");
  String ssid = json_util::extractString(body, "ssid");
  String pass = json_util::extractString(body, "pass");
  if (ssid.isEmpty()) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"empty SSID\"}");
    return;
  }

  Serial.printf("[wifi] connect → %s\r\n", ssid.c_str());
  app_.dns().stop();

  WiFi.mode(WIFI_AP_STA);
  WiFi.setSleep(WIFI_PS_NONE);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < kStaTimeoutMs) {
    delay(200);
    yield();
  }

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP);
    app_.dns().start(kDnsPort, "*", WiFi.softAPIP());
    server.send(200, "application/json",
                "{\"ok\":false,\"error\":\"could not connect (timeout/password)\"}");
    return;
  }

  app_.wifiStore().upsert(ssid, pass);
  app_.wifiStore().setCurrentSsid(ssid);

  String resp = String("{\"ok\":true,\"host\":\"") + kHostname + "\",\"ip\":\"" +
                WiFi.localIP().toString() + "\"}";
  server.send(200, "application/json", resp);
  delay(500);

  app_.setPortalMode(false);
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  app_.wifiService().startStaServices();
  Serial.printf("[wifi] OK %s → %s.local (%s)\r\n", ssid.c_str(), kHostname,
                WiFi.localIP().toString().c_str());
}

void HttpServer::handleNetworksGet() {
  WebServer &server = app_.server();
  WifiStore &store = app_.wifiStore();
  String json = "{\"networks\":[";
  for (uint8_t i = 0; i < store.count(); i++) {
    if (i) {
      json += ",";
    }
    json += "{\"ssid\":\"";
    const String &ssid = store.at(i).ssid;
    for (size_t c = 0; c < ssid.length(); c++) {
      char ch = ssid[c];
      if (ch == '"' || ch == '\\') {
        json += '\\';
      }
      json += ch;
    }
    json += "\",\"current\":";
    json += (ssid == store.currentSsid()) ? "true" : "false";
    json += "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

void HttpServer::handleNetworksDelete() {
  WebServer &server = app_.server();
  String ssid;
  if (server.hasArg("plain")) {
    ssid = json_util::extractString(server.arg("plain"), "ssid");
  }
  if (ssid.isEmpty() && server.hasArg("ssid")) {
    ssid = server.arg("ssid");
  }
  if (ssid.isEmpty()) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing ssid\"}");
    return;
  }
  if (!app_.wifiStore().remove(ssid)) {
    server.send(404, "application/json", "{\"ok\":false,\"error\":\"not found\"}");
    return;
  }
  Serial.printf("[wifi] removed «%s»\r\n", ssid.c_str());
  server.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::handleInfo() {
  WebServer &server = app_.server();
  String json = String("{\"host\":\"") + kHostname + "\",\"id\":\"" DEVICE_ID_STR "\",\"ip\":\"" +
                (app_.portalMode() ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) +
                "\",\"mode\":\"" + String(app_.portalMode() ? "portal" : "sta") +
                "\",\"version\":\"" + String(kFwGit) + "\"}";
  server.send(200, "application/json", json);
}

void HttpServer::handleBtConfigGet() {
  WebServer &server = app_.server();
  BtStore &store = app_.btStore();
  String json = "{\"name\":\"";
  appendJsonStr(json, store.name());
  json += "\",\"pin\":\"";
  appendJsonStr(json, store.pin());
  json += "\",\"connected\":";
  json += app_.serialBridge().connected() ? "true" : "false";
  json += ",\"mac\":\"";
  appendJsonStr(json, btMacString());
  json += "\"";
  app_.serialBridge().appendStatusJson(json);
  json += '}';
  server.send(200, "application/json", json);
}

void HttpServer::handleBtConfigPost() {
  WebServer &server = app_.server();
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing body\"}");
    return;
  }
  String body = server.arg("plain");
  String name = json_util::extractString(body, "name");
  String pin = json_util::extractString(body, "pin");
  if (name.isEmpty() || name.length() > 32) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid name\"}");
    return;
  }
  if (pin.isEmpty() || pin.length() > 16) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid pin\"}");
    return;
  }
  BtStore &store = app_.btStore();
  store.setName(name);
  store.setPin(pin);
  store.persist();
  app_.serialBridge().applyConfig();
  server.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::handleBtUnpair() {
  WebServer &server = app_.server();
  app_.serialBridge().clearBondsAndRestart();
  server.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::handleBtRestart() {
  WebServer &server = app_.server();
  app_.serialBridge().restartSpp();
  server.send(200, "application/json", "{\"ok\":true}");
}

void HttpServer::handleReboot() {
  WebServer &server = app_.server();
  server.send(200, "text/plain", "OK");
  delay(200);
  ESP.restart();
}

void HttpServer::handleStatus() {
  WebServer &server = app_.server();
  String ip = app_.portalMode() ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  String json = "{";
  json += "\"ok\":true";
  json += ",\"host\":\"" + String(kHostname) + "\"";
  json += ",\"id\":\"" DEVICE_ID_STR "\"";
  json += ",\"version\":\"" + String(kFwGit) + "\"";
  json += ",\"ip\":\"" + ip + "\"";
  json += ",\"mode\":\"" + String(app_.portalMode() ? "portal" : "sta") + "\"";
  json += ",\"wifi_connected\":" +
          String((!app_.portalMode() && WiFi.status() == WL_CONNECTED) ? "true" : "false");
  if (!app_.portalMode() && WiFi.status() == WL_CONNECTED) {
    json += ",\"rssi\":" + String(WiFi.RSSI());
    json += ",\"ssid\":\"";
    String ssid = WiFi.SSID();
    for (size_t i = 0; i < ssid.length(); i++) {
      char c = ssid[i];
      if (c == '"' || c == '\\') {
        json += '\\';
      }
      json += c;
    }
    json += "\"";
  }
  json += ",\"uptime_ms\":" + String(millis());
  json += ",\"free_heap\":" + String(ESP.getFreeHeap());
  json += ",\"ws_clients\":" + String(app_.webSocket().connectedClients());
  json += "}";
  server.send(200, "application/json", json);
}

void HttpServer::handleNotFound() {
  WebServer &server = app_.server();
  if (app_.portalMode()) {
    if (isCaptiveProbe(server.uri())) {
      handleCaptive();
      return;
    }
    sendPortal();
    return;
  }
  server.send(404, "text/plain", "Not found");
}

void HttpServer::setupRoutes() {
  WebServer &server = app_.server();

  server.on("/", HTTP_GET, [this]() { handleRoot(); });
  server.on("/portal.css", HTTP_GET, [this]() { sendPortalCss(); });
  server.on("/portal.js", HTTP_GET, [this]() { sendPortalJs(); });
  server.on("/app.css", HTTP_GET, [this]() { sendAppCss(); });
  server.on("/app.js", HTTP_GET, [this]() { sendAppJs(); });
  server.on("/api/scan", HTTP_GET, [this]() { handleScan(); });
  server.on("/api/connect", HTTP_POST, [this]() { handleConnect(); });
  server.on("/api/networks", HTTP_GET, [this]() { handleNetworksGet(); });
  server.on("/api/networks", HTTP_DELETE, [this]() { handleNetworksDelete(); });
  server.on("/api/info", HTTP_GET, [this]() { handleInfo(); });
  server.on("/api/bt", HTTP_GET, [this]() { handleBtConfigGet(); });
  server.on("/api/bt", HTTP_POST, [this]() { handleBtConfigPost(); });
  server.on("/api/bt/unpair", HTTP_POST, [this]() { handleBtUnpair(); });
  server.on("/api/bt/restart", HTTP_POST, [this]() { handleBtRestart(); });
  server.on("/api/reboot", HTTP_POST, [this]() { handleReboot(); });
  server.on("/status", HTTP_GET, [this]() { handleStatus(); });
  server.on("/serial", HTTP_POST, [this]() { app_.serialBridge().handleSerialPost(); });
  server.on(
      "/update", HTTP_POST, [this]() { app_.otaHttp().handleUpdateDone(); },
      [this]() { app_.otaHttp().handleUpdate(); });
  server.on("/generate_204", HTTP_GET, [this]() { handleCaptive(); });
  server.on("/gen_204", HTTP_GET, [this]() { handleCaptive(); });
  server.on("/hotspot-detect.html", HTTP_GET, [this]() { handleCaptive(); });
  server.on("/connecttest.txt", HTTP_GET, [this]() { handleCaptive(); });
  server.on("/ncsi.txt", HTTP_GET, [this]() { handleCaptive(); });
  server.on("/fwlink", HTTP_GET, [this]() { handleCaptive(); });
  server.onNotFound([this]() { handleNotFound(); });
}
