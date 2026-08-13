#include <WiFiS3.h>
#include <ArduinoJson.h>

// ==== Настройки Wi-Fi ====
const char* ssid     = "YOUR_SSID";
const char* password = "YOUR_PASSWORD";

// ==== Разрешённые для управления пины ====
// Пины 0 и 1 заняты аппаратным Serial (USB) — не трогаем.
// A0..A5 адресуются как цифровые 14..19.
const int OUTPUT_PINS[] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13,
                            14, 15, 16, 17, 18, 19};
const int OUTPUT_PINS_COUNT = sizeof(OUTPUT_PINS) / sizeof(OUTPUT_PINS[0]);

// Максимум пинов в одном запросе и лимит на размер тела запроса
const int MAX_PINS_PER_REQUEST = 16;
const size_t MAX_BODY_SIZE = 512;

WiFiServer server(80);

bool isAllowedPin(int pin) {
  for (int i = 0; i < OUTPUT_PINS_COUNT; i++) {
    if (OUTPUT_PINS[i] == pin) return true;
  }
  return false;
}

void clearAllPins() {
  for (int i = 0; i < OUTPUT_PINS_COUNT; i++) {
    digitalWrite(OUTPUT_PINS[i], LOW);
  }
}

void sendResponse(WiFiClient& client, int code, const char* body) {
  client.print("HTTP/1.1 ");
  client.print(code);
  client.println(code == 200 ? " OK" : " Bad Request");
  client.println("Content-Type: text/plain");
  client.print("Content-Length: ");
  client.println(strlen(body));
  client.println("Connection: close");
  client.println();
  client.print(body);
}

void setup() {
  Serial.begin(115200);

  for (int i = 0; i < OUTPUT_PINS_COUNT; i++) {
    pinMode(OUTPUT_PINS[i], OUTPUT);
    digitalWrite(OUTPUT_PINS[i], LOW);
  }

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  while (WiFi.localIP() == IPAddress(0, 0, 0, 0)) {
    delay(100);
    Serial.print(".");
  }
  
  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  server.begin();
}

void loop() {
  WiFiClient client = server.available();
  if (!client) return;

  // ---- строка запроса ----
  String requestLine = client.readStringUntil('\n');
  requestLine.trim();

  // ---- заголовки, ищем Content-Length ----
  int contentLength = 0;
  while (client.connected()) {
    String header = client.readStringUntil('\n');
    header.trim();
    if (header.length() == 0) break; // пустая строка = конец заголовков
    if (header.startsWith("Content-Length:")) {
      contentLength = header.substring(16).toInt();
    }
  }

  // ---- тело запроса ----
  String body = "";
  if (contentLength > 0) {
    if ((size_t)contentLength > MAX_BODY_SIZE) {
      sendResponse(client, 400, "Bad Request");
      client.stop();
      return;
    }
    int readBytes = 0;
    unsigned long startTime = millis();
    while (readBytes < contentLength && millis() - startTime < 3000) {
      if (client.available()) {
        body += (char)client.read();
        readBytes++;
      }
    }
    if (readBytes != contentLength) {
      sendResponse(client, 400, "Bad Request");
      client.stop();
      return;
    }
  }

  // ---- маршрутизация ----
  if (requestLine.startsWith("POST /set")) {
    StaticJsonDocument<256> doc;
    DeserializationError err = deserializeJson(doc, body);

    if (err || !doc.is<JsonArray>()) {
      sendResponse(client, 400, "Bad Request");
    } else {
      JsonArray arr = doc.as<JsonArray>();
      int applied = 0;
      for (JsonVariant v : arr) {
        if (!v.is<int>()) continue;
        int pin = v.as<int>();
        if (isAllowedPin(pin)) {
          digitalWrite(pin, HIGH);
          applied++;
        }
      }
      if (applied == 0) {
        sendResponse(client, 400, "Bad Request");
      } else {
        sendResponse(client, 200, "OK");
      }
    }
  } else if (requestLine.startsWith("POST /clear")) {
    clearAllPins();
    sendResponse(client, 200, "OK");
  } else {
    sendResponse(client, 400, "Bad Request");
  }

  client.stop();
}