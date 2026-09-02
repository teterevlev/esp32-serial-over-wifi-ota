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
  static void appendJsonStr(String &json, const String &s);
  static String btMacString();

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
  void handleBtConfigGet();
  void handleBtConfigPost();
  void handleBtUnpair();
  void handleBtRestart();
  void handleReboot();
  void handleNotFound();

  App &app_;
};
