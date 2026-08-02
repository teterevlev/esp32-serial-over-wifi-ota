#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <ESPmDNS.h>
#include <Update.h>
#include <ArduinoOTA.h>
#include <Preferences.h>
#include <WebSocketsServer.h>

#include "web/generated/portal.html.h"
#include "web/generated/portal.css.h"
#include "web/generated/portal.js.h"
#include "web/generated/app.html.h"
#include "web/generated/app.css.h"
#include "web/generated/app.js.h"

// Set at build time: -DDEVICE_ID=42  (see build.sh)
#ifndef DEVICE_ID
#define DEVICE_ID 1
#endif

#define _STR_HELPER(x) #x
#define _STR(x) _STR_HELPER(x)
#define DEVICE_ID_STR _STR(DEVICE_ID)

static const char *kHostname = "oleg-maket-" DEVICE_ID_STR;
static const char *kApSsidPrefix = "oleg-maket-" DEVICE_ID_STR "-setup";

static constexpr uint16_t kHttpPort = 80;
static constexpr uint16_t kDnsPort = 53;
static constexpr uint16_t kWsPort = 81;
static constexpr uint32_t kStaTimeoutMs = 20000;

WebServer server(kHttpPort);
DNSServer dnsServer;
WebSocketsServer webSocket(kWsPort);
Preferences prefs;

bool portalMode = false;

static constexpr uint8_t kMaxNets = 8;

struct WifiNet {
  String ssid;
  String pass;
};

static WifiNet gNets[kMaxNets];
static uint8_t gNetCount = 0;
static String gCurrentSsid;

static void startStaServices();
static void loadNets();
static void persistNets();
static void upsertNet(const String &ssid, const String &pass);
static bool removeNet(const String &ssid);
static bool trySavedNets();

// UI assets: web/*.html|css|js → web/generated/*.h (scripts/embed-web.sh)

static bool isCaptiveProbe(const String &uri) {
  return uri == "/generate_204" || uri == "/gen_204" || uri == "/hotspot-detect.html" ||
         uri == "/library/test/success.html" || uri == "/connecttest.txt" ||
         uri == "/ncsi.txt" || uri == "/fwlink" || uri == "/redirect" ||
         uri == "/canonical.html" || uri == "/success.txt";
}

static void sendPortal() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", PORTAL_HTML);
}

static void sendApp() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/html", APP_HTML);
}

static void sendPortalCss() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/css", PORTAL_CSS);
}

static void sendPortalJs() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "application/javascript", PORTAL_JS);
}

static void sendAppCss() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "text/css", APP_CSS);
}

static void sendAppJs() {
  server.sendHeader("Cache-Control", "no-cache");
  server.send_P(200, "application/javascript", APP_JS);
}

static void handleRoot() {
  if (portalMode) {
    sendPortal();
  } else {
    sendApp();
  }
}

static void handleCaptive() {
  if (portalMode) {
    server.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
    server.send(302, "text/plain", "");
  } else {
    server.send(200, "text/plain", "OK");
  }
}

static void handleScan() {
  // Non-blocking: WiFi.scanNetworks may already be running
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
  // unique SSIDs, best RSSI
  for (int i = 0; i < n; i++) {
    String ssid = WiFi.SSID(i);
    if (ssid.isEmpty()) continue;
    bool betterExists = false;
    for (int j = 0; j < n; j++) {
      if (j != i && WiFi.SSID(j) == ssid && WiFi.RSSI(j) > WiFi.RSSI(i)) {
        betterExists = true;
        break;
      }
    }
    if (betterExists) continue;
    if (json.length() > 1) json += ",";
    json += "{\"ssid\":\"";
    for (size_t c = 0; c < ssid.length(); c++) {
      char ch = ssid[c];
      if (ch == '"' || ch == '\\') json += '\\';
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

static bool tryConnectSta(const String &ssid, const String &pass, uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname(kHostname);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(200);
  }
  return WiFi.status() == WL_CONNECTED;
}

static void loadNets() {
  gNetCount = 0;
  uint8_t n = prefs.getUChar("n", 0);
  if (n > kMaxNets) n = kMaxNets;
  for (uint8_t i = 0; i < n; i++) {
    String ssid = prefs.getString(("s" + String(i)).c_str(), "");
    String pass = prefs.getString(("p" + String(i)).c_str(), "");
    if (ssid.isEmpty()) continue;
    gNets[gNetCount].ssid = ssid;
    gNets[gNetCount].pass = pass;
    gNetCount++;
  }
  // migrate from legacy ssid/pass keys
  if (gNetCount == 0) {
    String legacySsid = prefs.getString("ssid", "");
    String legacyPass = prefs.getString("pass", "");
    if (legacySsid.length()) {
      gNets[0].ssid = legacySsid;
      gNets[0].pass = legacyPass;
      gNetCount = 1;
      persistNets();
      prefs.remove("ssid");
      prefs.remove("pass");
    }
  }
}

static void persistNets() {
  prefs.putUChar("n", gNetCount);
  for (uint8_t i = 0; i < kMaxNets; i++) {
    String sk = "s" + String(i);
    String pk = "p" + String(i);
    if (i < gNetCount) {
      prefs.putString(sk.c_str(), gNets[i].ssid);
      prefs.putString(pk.c_str(), gNets[i].pass);
    } else {
      prefs.remove(sk.c_str());
      prefs.remove(pk.c_str());
    }
  }
}

static void upsertNet(const String &ssid, const String &pass) {
  for (uint8_t i = 0; i < gNetCount; i++) {
    if (gNets[i].ssid == ssid) {
      gNets[i].pass = pass;
      // move to front
      WifiNet tmp = gNets[i];
      for (uint8_t j = i; j > 0; j--) gNets[j] = gNets[j - 1];
      gNets[0] = tmp;
      persistNets();
      return;
    }
  }
  if (gNetCount >= kMaxNets) {
    // drop the last entry
    gNetCount = kMaxNets - 1;
  }
  for (uint8_t i = gNetCount; i > 0; i--) gNets[i] = gNets[i - 1];
  gNets[0].ssid = ssid;
  gNets[0].pass = pass;
  gNetCount++;
  persistNets();
}

static bool removeNet(const String &ssid) {
  for (uint8_t i = 0; i < gNetCount; i++) {
    if (gNets[i].ssid != ssid) continue;
    for (uint8_t j = i; j + 1 < gNetCount; j++) gNets[j] = gNets[j + 1];
    gNetCount--;
    persistNets();
    return true;
  }
  return false;
}

static bool trySavedNets() {
  for (uint8_t i = 0; i < gNetCount; i++) {
    Serial.printf("[wifi] try «%s»…\r\n", gNets[i].ssid.c_str());
    if (tryConnectSta(gNets[i].ssid, gNets[i].pass, kStaTimeoutMs)) {
      gCurrentSsid = gNets[i].ssid;
      return true;
    }
    WiFi.disconnect(false);
    delay(100);
  }
  return false;
}

static String extractJsonString(const String &body, const char *key) {
  String needle = String("\"") + key + "\"";
  int keyPos = body.indexOf(needle);
  if (keyPos < 0) return "";
  int colon = body.indexOf(':', keyPos);
  int q1 = body.indexOf('"', colon + 1);
  int q2 = body.indexOf('"', q1 + 1);
  if (q1 < 0 || q2 < 0) return "";
  String v = body.substring(q1 + 1, q2);
  v.replace("\\\"", "\"");
  v.replace("\\\\", "\\");
  return v;
}

static void handleConnect() {
  if (!server.hasArg("plain")) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing body\"}");
    return;
  }
  String body = server.arg("plain");
  String ssid = extractJsonString(body, "ssid");
  String pass = extractJsonString(body, "pass");
  if (ssid.isEmpty()) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"empty SSID\"}");
    return;
  }

  Serial.printf("[wifi] connect → %s\r\n", ssid.c_str());
  dnsServer.stop();

  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < kStaTimeoutMs) {
    delay(200);
    yield();
  }

  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect(false);
    WiFi.mode(WIFI_AP);
    dnsServer.start(kDnsPort, "*", WiFi.softAPIP());
    server.send(200, "application/json",
                "{\"ok\":false,\"error\":\"could not connect (timeout/password)\"}");
    return;
  }

  upsertNet(ssid, pass);
  gCurrentSsid = ssid;

  String resp = String("{\"ok\":true,\"host\":\"") + kHostname +
                "\",\"ip\":\"" + WiFi.localIP().toString() + "\"}";
  server.send(200, "application/json", resp);
  delay(500);

  portalMode = false;
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  startStaServices();
  Serial.printf("[wifi] OK %s → %s.local (%s)\r\n", ssid.c_str(), kHostname,
                WiFi.localIP().toString().c_str());
}

static void handleNetworksGet() {
  String json = "{\"networks\":[";
  for (uint8_t i = 0; i < gNetCount; i++) {
    if (i) json += ",";
    json += "{\"ssid\":\"";
    for (size_t c = 0; c < gNets[i].ssid.length(); c++) {
      char ch = gNets[i].ssid[c];
      if (ch == '"' || ch == '\\') json += '\\';
      json += ch;
    }
    json += "\",\"current\":";
    json += (gNets[i].ssid == gCurrentSsid) ? "true" : "false";
    json += "}";
  }
  json += "]}";
  server.send(200, "application/json", json);
}

static void handleNetworksDelete() {
  String ssid;
  if (server.hasArg("plain")) {
    ssid = extractJsonString(server.arg("plain"), "ssid");
  }
  if (ssid.isEmpty() && server.hasArg("ssid")) {
    ssid = server.arg("ssid");
  }
  if (ssid.isEmpty()) {
    server.send(400, "application/json", "{\"ok\":false,\"error\":\"missing ssid\"}");
    return;
  }
  if (!removeNet(ssid)) {
    server.send(404, "application/json", "{\"ok\":false,\"error\":\"not found\"}");
    return;
  }
  Serial.printf("[wifi] removed «%s»\r\n", ssid.c_str());
  server.send(200, "application/json", "{\"ok\":true}");
}

static void handleInfo() {
  String json = String("{\"host\":\"") + kHostname + "\",\"id\":\"" DEVICE_ID_STR "\",\"ip\":\"" +
                (portalMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString()) +
                "\",\"mode\":\"" + String(portalMode ? "portal" : "sta") + "\"}";
  server.send(200, "application/json", json);
}

static void handleStatus() {
  String ip = portalMode ? WiFi.softAPIP().toString() : WiFi.localIP().toString();
  String json = "{";
  json += "\"ok\":true";
  json += ",\"host\":\"" + String(kHostname) + "\"";
  json += ",\"id\":\"" DEVICE_ID_STR "\"";
  json += ",\"ip\":\"" + ip + "\"";
  json += ",\"mode\":\"" + String(portalMode ? "portal" : "sta") + "\"";
  json += ",\"wifi_connected\":" + String((!portalMode && WiFi.status() == WL_CONNECTED) ? "true" : "false");
  if (!portalMode && WiFi.status() == WL_CONNECTED) {
    json += ",\"rssi\":" + String(WiFi.RSSI());
    json += ",\"ssid\":\"";
    String ssid = WiFi.SSID();
    for (size_t i = 0; i < ssid.length(); i++) {
      char c = ssid[i];
      if (c == '"' || c == '\\') json += '\\';
      json += c;
    }
    json += "\"";
  }
  json += ",\"uptime_ms\":" + String(millis());
  json += ",\"free_heap\":" + String(ESP.getFreeHeap());
  json += ",\"ws_clients\":" + String(webSocket.connectedClients());
  json += "}";
  server.send(200, "application/json", json);
}

// Write body to Serial; do not read Serial. Returns OK.
static void handleSerialPost() {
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

static void handleUpdate() {
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    Serial.printf("[ota] start: %s\r\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      Serial.printf("[ota] success: %u bytes\r\n", upload.totalSize);
    } else {
      Update.printError(Serial);
    }
  }
}

static void handleUpdateDone() {
  if (Update.hasError()) {
    server.send(500, "text/plain", "OTA failed");
  } else {
    server.send(200, "text/plain", "OK");
    delay(200);
    ESP.restart();
  }
}

static void handleNotFound() {
  if (portalMode) {
    if (isCaptiveProbe(server.uri())) {
      handleCaptive();
      return;
    }
    sendPortal();
    return;
  }
  server.send(404, "text/plain", "Not found");
}

static void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length) {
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

static void startPortal() {
  portalMode = true;
  // AP_STA so we can scan while the setup AP is up
  WiFi.mode(WIFI_AP_STA);
  String apSsid = kApSsidPrefix;
  WiFi.softAP(apSsid.c_str());
  delay(100);
  IPAddress ip = WiFi.softAPIP();
  dnsServer.start(kDnsPort, "*", ip);
  WiFi.scanNetworks(true, true);
  Serial.printf("[wifi] portal AP «%s»  http://%s/\r\n", apSsid.c_str(), ip.toString().c_str());
}

static void startStaServices() {
  portalMode = false;
  ArduinoOTA.setHostname(kHostname);
  ArduinoOTA.onStart([]() { Serial.println("[ota] ArduinoOTA start"); });
  ArduinoOTA.onEnd([]() { Serial.println("[ota] ArduinoOTA end"); });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("[ota] ArduinoOTA err %u\r\n", e); });
  ArduinoOTA.begin();
  // ArduinoOTA starts mDNS; add http for the browser UI
  MDNS.addService("http", "tcp", kHttpPort);
  Serial.printf("[mdns] %s.local  (IDE Network Port / HTTP)\r\n", kHostname);
}

static void setupRoutes() {
  server.on("/", HTTP_GET, handleRoot);
  server.on("/portal.css", HTTP_GET, sendPortalCss);
  server.on("/portal.js", HTTP_GET, sendPortalJs);
  server.on("/app.css", HTTP_GET, sendAppCss);
  server.on("/app.js", HTTP_GET, sendAppJs);
  server.on("/api/scan", HTTP_GET, handleScan);
  server.on("/api/connect", HTTP_POST, handleConnect);
  server.on("/api/networks", HTTP_GET, handleNetworksGet);
  server.on("/api/networks", HTTP_DELETE, handleNetworksDelete);
  server.on("/api/info", HTTP_GET, handleInfo);
  server.on("/status", HTTP_GET, handleStatus);
  server.on("/serial", HTTP_POST, handleSerialPost);
  server.on(
      "/update", HTTP_POST,
      []() { handleUpdateDone(); },
      []() { handleUpdate(); });
  // captive probes
  server.on("/generate_204", HTTP_GET, handleCaptive);
  server.on("/gen_204", HTTP_GET, handleCaptive);
  server.on("/hotspot-detect.html", HTTP_GET, handleCaptive);
  server.on("/connecttest.txt", HTTP_GET, handleCaptive);
  server.on("/ncsi.txt", HTTP_GET, handleCaptive);
  server.on("/fwlink", HTTP_GET, handleCaptive);
  server.onNotFound(handleNotFound);
}

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\r\n[boot] %s  id=%s\r\n", kHostname, DEVICE_ID_STR);

  prefs.begin("wifi", false);
  loadNets();

  bool connected = trySavedNets();

  if (connected) {
    Serial.printf("[wifi] connected %s\r\n", WiFi.localIP().toString().c_str());
    startStaServices();
  } else {
    Serial.println("[wifi] no network → captive portal");
    startPortal();
  }

  setupRoutes();
  server.begin();
  webSocket.begin();
  webSocket.onEvent(onWsEvent);
  Serial.printf("[http] :%u  [ws] :%u\r\n", kHttpPort, kWsPort);
}

void loop() {
  if (portalMode) {
    dnsServer.processNextRequest();
  } else {
    ArduinoOTA.handle();
  }
  server.handleClient();
  webSocket.loop();

  // Serial → browser
  while (Serial.available()) {
    char buf[128];
    size_t n = Serial.readBytes(buf, sizeof(buf));
    if (n) {
      webSocket.broadcastTXT(buf, n);
    }
  }
}
