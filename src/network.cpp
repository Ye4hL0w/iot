#include "config.h"
#include "network.h"
#include <ArduinoJson.h>
#include <HTTPClient.h>

void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("ESP32-AkiJerem");

  //wifiMulti.addAP("IOT",    "iotmiage");
  //wifiMulti.addAP("iPhone", "12345678");
  wifiMulti.addAP("Jerem",  "12345678");

  Serial.print("Connexion WiFi");
  int nbtry = 0;
  while (wifiMulti.run() != WL_CONNECTED && nbtry < 10) {
    delay(1000);
    Serial.print(".");
    nbtry++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connecté !");
    Serial.print("IP : ");     Serial.println(WiFi.localIP());
    Serial.print("SSID : ");   Serial.println(WiFi.SSID());
    Serial.print("MAC : ");    Serial.println(WiFi.macAddress());
    Serial.print("RSSI : ");   Serial.print(WiFi.RSSI()); Serial.println(" dBm");
    Serial.print("BSSID : ");  Serial.println(WiFi.BSSIDstr());
  } else {
    Serial.println("\nWiFi non connecté !");
  }
}

String buildJson() {
  //StaticJsonDocument<2048> doc;
  JsonDocument doc;
  // StaticJsonDcoument, lorsqu'on compile, il nous affiche qu'il est déprécié et qu'il faudra
  // utiliser JsonDocument
  
  JsonObject status = doc["status"].to<JsonObject>();
  status["temperature"] = last_temp;
  status["light"]       = last_light;
  status["regul"]       = regulState;
  status["fire"]        = (last_temp > 28);
  status["heat"]        = heaterState;
  status["cold"]        = coolerState;
  status["fanspeed"]    = fanSpeed;

  JsonObject location = doc["location"].to<JsonObject>();
  location["room"]    = "312";
  location["address"] = "Les lucioles";
  JsonObject gps = location["gps"].to<JsonObject>();
  gps["lat"] = 43.687576;
  gps["lon"] = 7.329955;
  
  JsonObject regul = doc["regul"].to<JsonObject>();
  regul["lt"] = low_threshold;
  regul["ht"] = high_threshold;

  JsonObject info = doc["info"].to<JsonObject>();
  info["ident"] = "ESP32-AkiJerem";
  info["user"]  = "AkiraJeremy";
  info["loc"]   = "A Biot";

  JsonObject net = doc["net"].to<JsonObject>();
  net["uptime"] = String(millis() / 1000) + "s";
  net["ssid"]   = WiFi.SSID();
  net["mac"]    = WiFi.macAddress();
  net["ip"]     = WiFi.localIP().toString();

  JsonObject reporthost = doc["reporthost"].to<JsonObject>();
  reporthost["target_ip"]   = target_ip;
  reporthost["target_port"] = target_port;
  reporthost["sp"]          = target_sp;

  String out;
  serializeJson(doc, out);
  return out;
}

void sendSerialData(float temperature, int light) {
  last_temp  = temperature;
  last_light = light;
  Serial.println(buildJson());
}

void sendReport() {
  if (target_ip == "" || target_sp == 0) return;
  if (WiFi.status() != WL_CONNECTED) return;

  HTTPClient http;
  String url = "http://" + target_ip + ":"
             + String(target_port)
             + "/esp?mac=" + WiFi.macAddress();

  http.begin(url);
  http.addHeader("Content-Type", "application/json");

  int code = http.POST(buildJson());
  Serial.printf("POST /esp → %d\n", code);
  http.end();
}
