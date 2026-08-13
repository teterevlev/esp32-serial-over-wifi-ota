#pragma once

#include <Arduino.h>
#include <cstdint>

class App;

class WifiService {
 public:
  explicit WifiService(App &app) : app_(app) {}

  void startPortal();
  void startStaServices();
  void loop();

 private:
  void applyStaRadioSettings();
  bool beginCurrentNet();

  App &app_;
  bool otaConfigured_ = false;
  bool staWasConnected_ = false;
  uint32_t lastReconnectMs_ = 0;
};
