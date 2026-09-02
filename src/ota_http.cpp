#include "ota_http.hpp"

#include <Update.h>

#include "app.hpp"

void OtaHttp::handleUpdate() {
  WebServer &server = app_.server();
  HTTPUpload &upload = server.upload();
  if (upload.status == UPLOAD_FILE_START) {
    app_.setOtaBusy(true);
    app_.serialBridge().pauseForOta();
    Serial.printf("[ota] start: %s\r\n", upload.filename.c_str());
    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_WRITE) {
    if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_END) {
    if (Update.end(true)) {
      Serial.printf("[ota] success: %u bytes\r\n", upload.totalSize);
    } else {
      Update.printError(Serial);
    }
  } else if (upload.status == UPLOAD_FILE_ABORTED) {
    Serial.println("[ota] aborted");
    Update.abort();
    app_.setOtaBusy(false);
    app_.serialBridge().resumeAfterOtaAbort();
  }
}

void OtaHttp::handleUpdateDone() {
  WebServer &server = app_.server();
  if (Update.hasError()) {
    app_.setOtaBusy(false);
    app_.serialBridge().resumeAfterOtaAbort();
    server.send(500, "text/plain", "OTA failed");
    return;
  }
  server.send(200, "text/plain", "OK");
  server.client().flush();
  delay(500);
  ESP.restart();
}
