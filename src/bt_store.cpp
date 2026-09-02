#include "bt_store.hpp"

void BtStore::load() {
  prefs_.begin("bt", false);
  name_ = prefs_.getString("name", kBtDefaultName);
  pin_ = prefs_.getString("pin", kBtDefaultPin);
  if (name_.isEmpty()) {
    name_ = kBtDefaultName;
  }
  if (pin_.isEmpty()) {
    pin_ = kBtDefaultPin;
  }
}

void BtStore::persist() {
  prefs_.putString("name", name_);
  prefs_.putString("pin", pin_);
}
