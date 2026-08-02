#pragma once

#include <DNSServer.h>

class App;

class WifiService {
 public:
  explicit WifiService(App &app) : app_(app) {}

  void startPortal();
  void startStaServices();

 private:
  App &app_;
};
