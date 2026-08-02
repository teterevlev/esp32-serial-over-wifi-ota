#pragma once

#include <Arduino.h>

class App;

class HttpServer {
 public:
  explicit HttpServer(App &app) : app_(app) {}

  void begin();
  void loop();

 private:
  void setupRoutes();

  static bool isCaptiveProbe(const String &uri);
  void sendPortal();
  void sendApp();
  void sendPortalCss();
  void sendPortalJs();
  void sendAppCss();
  void sendAppJs();
  void handleRoot();
  void handleCaptive();
  void handleScan();
  void handleConnect();
  void handleNetworksGet();
  void handleNetworksDelete();
  void handleInfo();
  void handleStatus();
  void handleNotFound();

  App &app_;
};
