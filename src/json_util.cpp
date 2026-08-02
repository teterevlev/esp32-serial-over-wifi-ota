#include "json_util.hpp"

namespace json_util {

String extractString(const String &body, const char *key) {
  String needle = String("\"") + key + "\"";
  int keyPos = body.indexOf(needle);
  if (keyPos < 0) {
    return "";
  }
  int colon = body.indexOf(':', keyPos);
  int q1 = body.indexOf('"', colon + 1);
  int q2 = body.indexOf('"', q1 + 1);
  if (q1 < 0 || q2 < 0) {
    return "";
  }
  String v = body.substring(q1 + 1, q2);
  v.replace("\\\"", "\"");
  v.replace("\\\\", "\\");
  return v;
}

}  // namespace json_util
