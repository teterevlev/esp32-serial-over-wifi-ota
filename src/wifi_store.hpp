#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "config.hpp"

struct WifiNet {
  String ssid;
  String pass;
};

class WifiStore {
 public:
  explicit WifiStore(Preferences &prefs) : prefs_(prefs) {}

  void load();
  void persist();
  void upsert(const String &ssid, const String &pass);
  bool remove(const String &ssid);
  bool trySavedNets();
  static bool tryConnectSta(const String &ssid, const String &pass, uint32_t timeoutMs);

  uint8_t count() const { return count_; }
  const WifiNet &at(uint8_t i) const { return nets_[i]; }
  const String &currentSsid() const { return currentSsid_; }
  void setCurrentSsid(const String &ssid) { currentSsid_ = ssid; }

 private:
  Preferences &prefs_;
  WifiNet nets_[kMaxNets]{};
  uint8_t count_ = 0;
  String currentSsid_;
};
