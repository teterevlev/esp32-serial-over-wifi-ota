#pragma once

#include <Arduino.h>
#include <Preferences.h>

#include "config.hpp"

class BtStore {
 public:
  void load();
  void persist();

  const String &name() const { return name_; }
  const String &pin() const { return pin_; }
  void setName(const String &name) { name_ = name; }
  void setPin(const String &pin) { pin_ = pin; }

 private:
  Preferences prefs_;
  String name_;
  String pin_;
};
