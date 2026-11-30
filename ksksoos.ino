#include <M5StickC.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>

const char* ssid = "M5stick";
const char* password = "12345678";
const char* serverUrl = "https://sytem5.onrender.com/api/heartbeat";

const unsigned long pollIntervalMs = 3000;
unsigned long lastPoll = 0;

WiFiClientSecure secureClient;

void showStatus(const char* line1, const char* line2 = "") {
  M5.Lcd.fillScreen(BLACK);
  M5.Lcd.setCursor(0, 12);
  M5.Lcd.println(line1);
  if (line2[0] != '\0') {
    M5.Lcd.println(line2);
  }
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  showStatus("Wi-Fi...", ssid);

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) {
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    showStatus("Wi-Fi OK", WiFi.localIP().toString().c_str());
  } else {
    showStatus("Wi-Fi FAIL", ssid);
  }
}

void sendHeartbeat() {
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  http.begin(secureClient, serverUrl);
  http.addHeader("Content-Type", "application/json");
  http.setTimeout(8000);

  StaticJsonDocument<256> doc;
  doc["ip"] = WiFi.localIP().toString();
  doc["heap"] = ESP.getFreeHeap();

  String body;
  serializeJson(doc, body);

  int httpCode = http.POST(body);
  Serial.printf("Heartbeat HTTP: %d\n", httpCode);

  if (httpCode > 0) {
    String resp = http.getString();
    Serial.println(resp);
    showStatus("HB OK", String("Code: " + String(httpCode)).c_str());
  } else {
    showStatus("HB ERR", http.errorToString(httpCode).c_str());
  }

  http.end();
}

void setup() {
  M5.begin();
  Serial.begin(115200);
  M5.Lcd.setRotation(3);
  M5.Lcd.setTextSize(1);

  secureClient.setInsecure();
  connectWiFi();
}

void loop() {
  M5.update();

  if (WiFi.status() != WL_CONNECTED) {
    delay(3000);
    connectWiFi();
    return;
  }

  if (millis() - lastPoll >= pollIntervalMs) {
    lastPoll = millis();
    sendHeartbeat();
  }
}