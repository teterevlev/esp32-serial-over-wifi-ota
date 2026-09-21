#pragma once

#include <WebServer.h>
#include <WebSocketsServer.h>
#include <cstdint>

#include "config.hpp"

class App;

class Lamps {
 public:
  explicit Lamps(App &app) : app_(app) {}

  void begin();
  void loop();

  void handleSet();
  void handleClear();

  String stateJson() const;
  bool applyCommand(const String &json);

  static void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);

 private:
  void clearAll();
  void broadcastJson(const String &json);
  void queueBroadcast(const String &json);
  void flushBroadcast();
  void syncHardware();
  String commandSnapshotJson() const;
  String allOffCommandJson() const;

  App &app_;
  bool on_[kLedCount] = {};
  uint32_t color_[kLedCount] = {};
  String pendingWs_;
};
