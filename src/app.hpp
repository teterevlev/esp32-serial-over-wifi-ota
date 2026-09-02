#pragma once

#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>
#include <WebSocketsServer.h>

#include "bt_store.hpp"
#include "config.hpp"
#include "http_server.hpp"
#include "ota_http.hpp"
#include "serial_bridge.hpp"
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
  SerialBridge &serialBridge() { return serialBridge_; }
  BtStore &btStore() { return btStore_; }
  OtaHttp &otaHttp() { return otaHttp_; }
  HttpServer &httpServer() { return httpServer_; }

  bool portalMode() const { return portalMode_; }
  void setPortalMode(bool v) { portalMode_ = v; }

  // HTTP OTA in progress — loop services only the web server (Wi‑Fi + BT coexist poorly).
  bool otaBusy() const { return otaBusy_; }
  void setOtaBusy(bool v) { otaBusy_ = v; }

 private:
  App();

  WebServer server_;
  DNSServer dns_;
  WebSocketsServer webSocket_;
  Preferences prefs_;
  bool portalMode_ = false;
  bool otaBusy_ = false;

  WifiStore wifiStore_;
  WifiService wifiService_;
  BtStore btStore_;
  SerialBridge serialBridge_;
  OtaHttp otaHttp_;
  HttpServer httpServer_;
};
