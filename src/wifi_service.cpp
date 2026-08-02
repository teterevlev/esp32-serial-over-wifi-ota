#include "wifi_service.hpp"

#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "app.hpp"
#include "config.hpp"

void WifiService::startPortal() {
  app_.setPortalMode(true);
  // AP_STA so we can scan while the setup AP is up
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(kApSsidPrefix);
  delay(100);
  IPAddress ip = WiFi.softAPIP();
  app_.dns().start(kDnsPort, "*", ip);
  WiFi.scanNetworks(true, true);
  Serial.printf("[wifi] portal AP «%s»  http://%s/\r\n", kApSsidPrefix, ip.toString().c_str());
}

void WifiService::startStaServices() {
  app_.setPortalMode(false);
  ArduinoOTA.setHostname(kHostname);
  ArduinoOTA.onStart([]() { Serial.println("[ota] ArduinoOTA start"); });
  ArduinoOTA.onEnd([]() { Serial.println("[ota] ArduinoOTA end"); });
  ArduinoOTA.onError([](ota_error_t e) { Serial.printf("[ota] ArduinoOTA err %u\r\n", e); });
  ArduinoOTA.begin();
  // ArduinoOTA starts mDNS; add http for the browser UI
  MDNS.addService("http", "tcp", kHttpPort);
  Serial.printf("[mdns] %s.local  (IDE Network Port / HTTP)\r\n", kHostname);
}
