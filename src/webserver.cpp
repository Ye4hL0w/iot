#include "config.h"
#include "webserver.h"
#include "sensors.h"
#include <ArduinoJson.h>
#include <LittleFS.h>

void listDir(fs::FS &fs, const char *dirname, uint8_t levels) {
  Serial.printf("Listing directory: %s\r\n", dirname);

  File root = fs.open(dirname);
  if (!root || !root.isDirectory()) {
    Serial.println("Failed to open directory");
    return;
  }

  File file = root.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      Serial.print("  DIR : ");
      Serial.println(file.name());
      if (levels) listDir(fs, file.path(), levels - 1);
    } else {
      Serial.print("  FILE: ");
      Serial.print(file.name());
      Serial.print("\tSIZE: ");
      Serial.println(file.size());
    }
    file = root.openNextFile();
  }
}

String processor(const String& var) {
  if (var == "TEMPERATURE") return String(last_temp, 2);
  if (var == "LIGHT")       return String(last_light);
  if (var == "UPTIME")      return String(millis() / 1000);
  if (var == "WHERE")       return "Biot, Room 312";
  if (var == "IDENT")       return "ESP32-AkiJerem";
  if (var == "FIRE")        return (last_temp > FIRE_THRESHOLD) ? "OUI" : "NON";
  if (var == "COOLER")      return coolerState;
  if (var == "HEATER")      return heaterState;
  if (var == "SSID")        return WiFi.SSID();
  if (var == "MAC")         return WiFi.macAddress();
  if (var == "IP")          return WiFi.localIP().toString();
  if (var == "LT")          return String(low_threshold, 1);
  if (var == "HT")          return String(high_threshold, 1);
  if (var == "REGUL")         return regulState;
  if (var == "REPORT_STATUS") return (target_sp > 0) ? "ACTIF" : "INACTIF";
  if (var == "PRT_IP")        return target_ip;
  if (var == "PRT_PORT")      return String(target_port);
  if (var == "PRT_T")         return String(target_sp);
  return String();
}

void setupRoutes() {
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(LittleFS, "/index.html", String(), false, processor);
  });

  server.on("/temperature", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(200, "text/plain", String(last_temp, 2));
  });

  server.on("/light", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(200, "text/plain", String(last_light));
  });

  server.on("/value", HTTP_GET, [](AsyncWebServerRequest* req) {
    JsonDocument doc;
    bool found = false;

    if (req->hasArg("temperature")) { doc["temperature"] = last_temp;        found = true; }
    if (req->hasArg("light"))       { doc["light"]       = last_light;       found = true; }
    if (req->hasArg("fire"))        { doc["fire"]        = (last_temp > FIRE_THRESHOLD); found = true; }
    if (req->hasArg("ht"))          { doc["ht"]          = high_threshold;   found = true; }
    if (req->hasArg("lt"))          { doc["lt"]          = low_threshold;    found = true; }

    if (!found) { req->send(404, "text/plain", "Parametre inconnu"); return; }

    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });

  server.on("/set", HTTP_GET, [](AsyncWebServerRequest* req) {
    bool found = false;

    if (req->hasArg("ht"))   { high_threshold = req->arg("ht").toFloat();   found = true; }
    if (req->hasArg("lt"))   { low_threshold  = req->arg("lt").toFloat();   found = true; }
    if (req->hasArg("cool")) {
      coolerState = (req->arg("cool") == "on") ? "ON" : "OFF";
      Serial.println("Cooler → " + coolerState);
      found = true;
    }
    if (req->hasArg("heat")) {
      heaterState = (req->arg("heat") == "on") ? "ON" : "OFF";
      Serial.println("Heater → " + heaterState);
      found = true;
    }
    if (req->hasArg("fan")) {
      setFanSpeed(constrain(req->arg("fan").toInt(), 0, 255));
      Serial.printf("Fan → %d/255\n", fanSpeed);
      found = true;
    }

    if (!found) { req->send(404, "text/plain", "Parametre inconnu"); return; }
    req->send(200, "text/plain", "OK");
  });

  server.on("/target", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (req->hasArg("ip") && req->hasArg("port") && req->hasArg("sp")) {
      target_ip   = req->arg("ip");
      target_port = req->arg("port").toInt();
      target_sp   = req->arg("sp").toInt();
      Serial.printf("Reporting → %s:%d toutes les %ds\n",
                    target_ip.c_str(), target_port, target_sp);
    }
    req->send(LittleFS, "/index.html", String(), false, processor);
  });

  server.on("/esp.css", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(LittleFS, "/esp.css", "text/css");
  });

  // Fichiers demandés automatiquement par les navigateurs — on répond 204 pour éviter le spam LittleFS
  auto noContent = [](AsyncWebServerRequest* req) { req->send(204); };
  server.on("/favicon.ico",                      HTTP_GET, noContent);
  server.on("/apple-touch-icon.png",             HTTP_GET, noContent);
  server.on("/apple-touch-icon-precomposed.png", HTTP_GET, noContent);

  server.serveStatic("/", LittleFS, "/").setTemplateProcessor(processor);

  server.onNotFound([](AsyncWebServerRequest* req) {
    req->send(404, "text/plain", "Not found");
  });
}
