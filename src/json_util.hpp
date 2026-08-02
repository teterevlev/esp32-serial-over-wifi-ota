#pragma once

#include <Arduino.h>

namespace json_util {

String extractString(const String &body, const char *key);

}  // namespace json_util
