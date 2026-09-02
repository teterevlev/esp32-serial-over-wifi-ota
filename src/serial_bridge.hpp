#pragma once

#include <Arduino.h>
#include <BluetoothSerial.h>
#include <WebSocketsServer.h>
#include <WebServer.h>

class App;

class SerialBridge {
 public:
  explicit SerialBridge(App &app) : app_(app) {}

  void begin();
  void loop();
  void applyConfig();
  void handleSerialPost();
  void clearBondsAndRestart();
  /** Restart SPP advertise without clearing bonds (Windows reconnect probe). */
  void restartSpp();
  /** Stop SPP (+ drop WS peers) so HTTP OTA can use the radio. */
  void pauseForOta();
  void resumeAfterOtaAbort();

  bool connected() { return serialBt_.hasClient(); }
  void writeFromWeb(const uint8_t *data, size_t len);

  /** Append debug fields into an open JSON object (leading comma included). */
  void appendStatusJson(String &json);

  static void onWsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t length);

 private:
  void startBt();
  void restartBtAfterDisconnect();
  void noteSppEvent(bool up);

  App &app_;
  BluetoothSerial serialBt_;
  bool sppWasConnected_ = false;
  bool restartPending_ = false;
  uint32_t restartAtMs_ = 0;

  uint32_t sppUpCount_ = 0;
  uint32_t sppDownCount_ = 0;
  uint32_t sppRestartCount_ = 0;
  uint32_t lastSppUpMs_ = 0;
  uint32_t lastSppDownMs_ = 0;
  String lastEvent_;  // "up" / "down" / "restart" / …
};
