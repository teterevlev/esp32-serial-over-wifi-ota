#pragma once

#include <WebSocketsServer.h>
#include <WebServer.h>

class App;

class SerialBridge {
 public:
  explicit SerialBridge(App &app) : app_(app) {}

  void begin();
  void loop();
  void handleSerialPost();

  static void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);

 private:
  App &app_;
};
