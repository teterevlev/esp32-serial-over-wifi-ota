#pragma once

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

#include "config.hpp"
#include "http_server.hpp"
#include "lamps.hpp"
#include "ota_http.hpp"
#include "wifi_service.hpp"
#include "wifi_store.hpp"

class App {
 public:
  static App &instance();

  void setup();
  void loop();

  WebServer &server() { return server_; }
  DNSServer &dns() { return dns_; }
  WebSocketsServer &webSocket() { return webSocket_; }
  Preferences &prefs() { return prefs_; }
  WifiStore &wifiStore() { return wifiStore_; }
  WifiService &wifiService() { return wifiService_; }
  Lamps &lamps() { return lamps_; }
  OtaHttp &otaHttp() { return otaHttp_; }
  HttpServer &httpServer() { return httpServer_; }

  bool portalMode() const { return portalMode_; }
  void setPortalMode(bool v) { portalMode_ = v; }

 private:
  App();

  WebServer server_;
  DNSServer dns_;
  WebSocketsServer webSocket_;
  Preferences prefs_;
  bool portalMode_ = false;

  WifiStore wifiStore_;
  WifiService wifiService_;
  Lamps lamps_;
  OtaHttp otaHttp_;
  HttpServer httpServer_;
};
