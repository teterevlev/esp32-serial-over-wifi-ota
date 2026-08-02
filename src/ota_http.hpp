#pragma once

#include <WebServer.h>

class App;

class OtaHttp {
 public:
  explicit OtaHttp(App &app) : app_(app) {}

  void handleUpdate();
  void handleUpdateDone();

 private:
  App &app_;
};
