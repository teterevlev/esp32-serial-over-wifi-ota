#include "wifi_service.hpp"

#include <ArduinoOTA.h>
#include <ESPmDNS.h>
#include <WiFi.h>

#include "app.hpp"
#include "config.hpp"

void WifiService::applyStaRadioSettings() {
  WiFi.setSleep(WIFI_PS_NONE);
}

void WifiService::startPortal() {
  app_.setPortalMode(true);
  staWasConnected_ = false;
  // AP_STA so we can scan while the setup AP is up
  WiFi.mode(WIFI_AP_STA);
  applyStaRadioSettings();
  WiFi.softAP(kApSsidPrefix);
  delay(100);
  IPAddress ip = WiFi.softAPIP();
  app_.dns().start(kDnsPort, "*", ip);
  WiFi.scanNetworks(true, true);
  Serial.printf("[wifi] portal AP «%s»  http://%s/\r\n", kApSsidPrefix, ip.toString().c_str());
}

void WifiService::startStaServices() {
  app_.setPortalMode(false);
  applyStaRadioSettings();

  if (!otaConfigured_) {
    ArduinoOTA.setHostname(kHostname);
    ArduinoOTA.onStart([]() { Serial.println("[ota] ArduinoOTA start"); });
    ArduinoOTA.onEnd([]() { Serial.println("[ota] ArduinoOTA end"); });
    ArduinoOTA.onError([](ota_error_t e) { Serial.printf("[ota] ArduinoOTA err %u\r\n", e); });
    otaConfigured_ = true;
  } else {
    ArduinoOTA.end();
    MDNS.end();
  }

  ArduinoOTA.begin();
  // ArduinoOTA starts mDNS; add http for the browser UI
  MDNS.addService("http", "tcp", kHttpPort);
  staWasConnected_ = (WiFi.status() == WL_CONNECTED);
  Serial.printf("[mdns] %s.local  (IDE Network Port / HTTP)\r\n", kHostname);
}

bool WifiService::beginCurrentNet() {
  WifiStore &store = app_.wifiStore();
  const String &ssid = store.currentSsid();
  if (ssid.isEmpty()) {
    return false;
  }
  String pass;
  for (uint8_t i = 0; i < store.count(); i++) {
    if (store.at(i).ssid == ssid) {
      pass = store.at(i).pass;
      break;
    }
  }
  WiFi.mode(WIFI_STA);
  applyStaRadioSettings();
  WiFi.setHostname(kHostname);
  WiFi.begin(ssid.c_str(), pass.c_str());
  Serial.printf("[wifi] reconnect «%s»…\r\n", ssid.c_str());
  return true;
}

void WifiService::loop() {
  if (app_.portalMode()) {
    return;
  }

  const bool connected = (WiFi.status() == WL_CONNECTED);
  if (connected) {
    if (!staWasConnected_) {
      Serial.printf("[wifi] restored %s\r\n", WiFi.localIP().toString().c_str());
      startStaServices();
    }
    staWasConnected_ = true;
    return;
  }

  if (staWasConnected_) {
    Serial.println("[wifi] lost connection");
    staWasConnected_ = false;
  }

  const uint32_t now = millis();
  if (now - lastReconnectMs_ < kWifiReconnectIntervalMs) {
    return;
  }
  lastReconnectMs_ = now;

  if (!beginCurrentNet()) {
    // No current SSID — try the saved list (blocking, rare path).
    if (app_.wifiStore().trySavedNets()) {
      startStaServices();
    }
  }
}
