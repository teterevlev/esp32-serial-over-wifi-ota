#include "app.hpp"

#include <Arduino.h>
#include <ArduinoOTA.h>
#include <WiFi.h>

App &App::instance() {
  static App app;
  return app;
}

App::App()
    : server_(kHttpPort),
      webSocket_(kWsPort),
      wifiStore_(prefs_),
      wifiService_(*this),
      lamps_(*this),
      otaHttp_(*this),
      httpServer_(*this) {}

void App::setup() {
  Serial.begin(115200);
  delay(200);
  Serial.printf("\r\n[boot] %s  id=%s  fw=%s\r\n", kHostname, DEVICE_ID_STR, kFwGit);

  prefs_.begin("wifi", false);
  wifiStore_.load();

  const bool connected = wifiStore_.trySavedNets();
  if (connected) {
    Serial.printf("[wifi] connected %s\r\n", WiFi.localIP().toString().c_str());
    wifiService_.startStaServices();
  } else {
    Serial.println("[wifi] no network → captive portal");
    wifiService_.startPortal();
  }

  httpServer_.begin();
  lamps_.begin();
  Serial.printf("[http] :%u  [ws] :%u  lamps=%d\r\n", kHttpPort, kWsPort, kOutputPinsCount);
}

void App::loop() {
  if (portalMode_) {
    dns_.processNextRequest();
  } else {
    ArduinoOTA.handle();
  }
  httpServer_.loop();
  lamps_.loop();
  httpServer_.loop();
  wifiService_.loop();
}
