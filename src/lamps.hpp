#pragma once

#include <WebSocketsServer.h>
#include <WebServer.h>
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

  static void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);

 private:
  void clearAll();
  void broadcastState();
  void queueBroadcast();
  void flushBroadcast();
  bool parseIndexArray(const String &body, int *outIdx, int maxOut, int &outCount) const;

  App &app_;
  bool on_[kOutputPinsCount] = {};
  bool pendingBroadcast_ = false;
};
