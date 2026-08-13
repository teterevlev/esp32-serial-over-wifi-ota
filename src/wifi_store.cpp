#include "wifi_store.hpp"

#include <WiFi.h>

#include "config.hpp"

void WifiStore::load() {
  count_ = 0;
  uint8_t n = prefs_.getUChar("n", 0);
  if (n > kMaxNets) {
    n = kMaxNets;
  }
  for (uint8_t i = 0; i < n; i++) {
    String ssid = prefs_.getString(("s" + String(i)).c_str(), "");
    String pass = prefs_.getString(("p" + String(i)).c_str(), "");
    if (ssid.isEmpty()) {
      continue;
    }
    nets_[count_].ssid = ssid;
    nets_[count_].pass = pass;
    count_++;
  }
  // migrate from legacy ssid/pass keys
  if (count_ == 0) {
    String legacySsid = prefs_.getString("ssid", "");
    String legacyPass = prefs_.getString("pass", "");
    if (legacySsid.length()) {
      nets_[0].ssid = legacySsid;
      nets_[0].pass = legacyPass;
      count_ = 1;
      persist();
      prefs_.remove("ssid");
      prefs_.remove("pass");
    }
  }
}

void WifiStore::persist() {
  prefs_.putUChar("n", count_);
  for (uint8_t i = 0; i < kMaxNets; i++) {
    String sk = "s" + String(i);
    String pk = "p" + String(i);
    if (i < count_) {
      prefs_.putString(sk.c_str(), nets_[i].ssid);
      prefs_.putString(pk.c_str(), nets_[i].pass);
    } else {
      prefs_.remove(sk.c_str());
      prefs_.remove(pk.c_str());
    }
  }
}

void WifiStore::upsert(const String &ssid, const String &pass) {
  for (uint8_t i = 0; i < count_; i++) {
    if (nets_[i].ssid == ssid) {
      nets_[i].pass = pass;
      WifiNet tmp = nets_[i];
      for (uint8_t j = i; j > 0; j--) {
        nets_[j] = nets_[j - 1];
      }
      nets_[0] = tmp;
      persist();
      return;
    }
  }
  if (count_ >= kMaxNets) {
    count_ = kMaxNets - 1;
  }
  for (uint8_t i = count_; i > 0; i--) {
    nets_[i] = nets_[i - 1];
  }
  nets_[0].ssid = ssid;
  nets_[0].pass = pass;
  count_++;
  persist();
}

bool WifiStore::remove(const String &ssid) {
  for (uint8_t i = 0; i < count_; i++) {
    if (nets_[i].ssid != ssid) {
      continue;
    }
    for (uint8_t j = i; j + 1 < count_; j++) {
      nets_[j] = nets_[j + 1];
    }
    count_--;
    persist();
    return true;
  }
  return false;
}

bool WifiStore::tryConnectSta(const String &ssid, const String &pass, uint32_t timeoutMs) {
  WiFi.mode(WIFI_STA);
  WiFi.setSleep(WIFI_PS_NONE);
  WiFi.setHostname(kHostname);
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < timeoutMs) {
    delay(200);
  }
  return WiFi.status() == WL_CONNECTED;
}

bool WifiStore::trySavedNets() {
  for (uint8_t i = 0; i < count_; i++) {
    Serial.printf("[wifi] try «%s»…\r\n", nets_[i].ssid.c_str());
    if (tryConnectSta(nets_[i].ssid, nets_[i].pass, kStaTimeoutMs)) {
      currentSsid_ = nets_[i].ssid;
      return true;
    }
    WiFi.disconnect(false);
    delay(100);
  }
  return false;
}
