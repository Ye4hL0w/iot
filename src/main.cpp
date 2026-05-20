#include <Arduino.h>
#include <OneWire.h>
#include <ArduinoJson.h>
#include <DallasTemperature.h>
#include <LittleFS.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ESPAsyncWebServer.h>
#include <HTTPClient.h>

#define FORMAT_LITTLEFS_IF_FAILED true

unsigned long loop_period = 1000;

const int LED_Light  = 19;
const int LED_Temp   = 14;
const int LED_System = 12;
const int LightPin   = 33;

OneWire oneWire(23);
DallasTemperature tempSensor(&oneWire);
WiFiMulti wifiMulti;
AsyncWebServer server(80);

// ── Valeurs capteurs globales ─────────────────────────────
float last_temp  = 0.0;
int   last_light = 0;

// ── Seuils ────────────────────────────────────────────────
float low_threshold  = 25.9;
float high_threshold = 26.0;

// ── Config reporting ──────────────────────────────────────
String target_ip   = "";
int    target_port = 1880;
int    target_sp   = 0;

// ── Timers non-bloquants ──────────────────────────────────
unsigned long lastSensorRead = 0;
unsigned long lastReport     = 0;
const unsigned long SENSOR_PERIOD = 2000;

/* -------- PROTOTYPES -------- */
void setupLEDs();
void setupSensors();
void setupWifi();
void setupRoutes();

float readTemperature();
int   readLight();

void manageLightLED(int lightValue);
void manageTempLED(float temperature);

void heartbeatSystemLED();
void sendSerialData(float temperature, int light);

String buildJson();
void   sendReport();
String processor(const String& var);

void listDir(fs::FS &fs, const char * dirname, uint8_t levels);

// ─── LittleFS ───────────────────────────────────────────
void listDir(fs::FS &fs, const char * dirname, uint8_t levels) {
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

// ─── WiFi ───────────────────────────────────────────────
void setupWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setHostname("ESP32-AkiJerem");

  wifiMulti.addAP("iPhone", "12345678");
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
    Serial.print("IP : ");
    Serial.println(WiFi.localIP());
    Serial.print("SSID : ");
    Serial.println(WiFi.SSID());
    Serial.print("MAC : ");
    Serial.println(WiFi.macAddress());
    Serial.print("RSSI : ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
    Serial.print("BSSID : ");
    Serial.println(WiFi.BSSIDstr());
  } else {
    Serial.println("\nWiFi non connecté !");
  }
}

// ─── Setup ──────────────────────────────────────────────
void setup() {
  Serial.begin(9600);
  delay(5000);
  setupLEDs();
  setupSensors();
  setupWifi();

  if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
    Serial.println("LittleFS Mount Failed");
    return;
  }
  Serial.println("LittleFS mounted successfully");
  listDir(LittleFS, "/", 1);

  setupRoutes();
  server.begin();
  Serial.print("Serveur HTTP démarré sur http://");
  Serial.println(WiFi.localIP());
}

// ─── Loop ───────────────────────────────────────────────
void loop() {
  unsigned long now = millis();

  // Lecture capteurs toutes les 2s (non-bloquant)
  if (now - lastSensorRead >= SENSOR_PERIOD) {
    lastSensorRead = now;
    float temperature = readTemperature();
    int   light       = readLight();
    manageLightLED(light);
    manageTempLED(temperature);
    heartbeatSystemLED();
    sendSerialData(temperature, light);
  }

  // Reporting périodique vers Node-RED
  if (target_sp > 0 &&
     (now - lastReport >= (unsigned long)target_sp * 1000)) {
    lastReport = now;
    sendReport();
  }
}

// ─── LEDs ───────────────────────────────────────────────
void setupLEDs() {
  pinMode(LED_Light,  OUTPUT);
  pinMode(LED_Temp,   OUTPUT);
  pinMode(LED_System, OUTPUT);
  digitalWrite(LED_Light,  LOW);
  digitalWrite(LED_Temp,   LOW);
  digitalWrite(LED_System, LOW);
}

// ─── Capteurs ───────────────────────────────────────────
void setupSensors() {
  tempSensor.begin();
}

float readTemperature() {
  tempSensor.requestTemperatures();
  return tempSensor.getTempCByIndex(0);
}

int readLight() {
  return analogRead(LightPin);
}

void manageLightLED(int lightValue) {
  if (lightValue > 3000) digitalWrite(LED_Light, HIGH);
  else                   digitalWrite(LED_Light, LOW);
}

void manageTempLED(float temperature) {
  if (temperature > 25) digitalWrite(LED_Temp, HIGH);
  else                  digitalWrite(LED_Temp, LOW);
}

void heartbeatSystemLED() {
  digitalWrite(LED_System, HIGH);
  delay(100);
  digitalWrite(LED_System, LOW);
}

// ─── JSON ───────────────────────────────────────────────
String buildJson() {
  JsonDocument doc;

  JsonObject status = doc["status"].to<JsonObject>();
  status["temperature"] = last_temp;
  status["light"]       = last_light;
  status["regul"]       = "HALT";
  status["fire"]        = (last_temp > 40);
  status["heat"]        = "OFF";
  status["cold"]        = "OFF";
  status["fanspeed"]    = 0;

  JsonObject location = doc["location"].to<JsonObject>();
  location["room"]    = "312";
  location["address"] = "Les lucioles";
  JsonObject gps = location["gps"].to<JsonObject>();
  gps["lat"] = 43.62453842;
  gps["lon"] = 7.050628185;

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

// ─── Serial Data (debug + mise à jour globales) ─────────
void sendSerialData(float temperature, int light) {
  last_temp  = temperature;
  last_light = light;
  Serial.println(buildJson());
}

// ─── Reporting vers Node-RED ────────────────────────────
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

// ─── Processor HTML ─────────────────────────────────────
String processor(const String& var) {
  if (var == "TEMPERATURE") return String(last_temp, 2);
  if (var == "LIGHT")       return String(last_light);
  if (var == "UPTIME")      return String(millis() / 1000);
  if (var == "WHERE")       return "Biot, Room 312";
  if (var == "IDENT")       return "ESP32-AkiJerem";
  if (var == "FIRE")        return (last_temp > 40) ? "OUI" : "NON";
  if (var == "COOLER")      return "OFF";
  if (var == "HEATER")      return "OFF";
  if (var == "SSID")        return WiFi.SSID();
  if (var == "MAC")         return WiFi.macAddress();
  if (var == "IP")          return WiFi.localIP().toString();
  if (var == "LT")          return String(low_threshold, 1);
  if (var == "HT")          return String(high_threshold, 1);
  if (var == "PRT_IP")      return target_ip;
  if (var == "PRT_PORT")    return String(target_port);
  if (var == "PRT_T")       return String(target_sp);
  return String();
}

// ─── Routes HTTP ────────────────────────────────────────
void setupRoutes() {

  server.serveStatic("/", LittleFS, "/").setTemplateProcessor(processor);

  // GET / → page admin
  server.on("/", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(LittleFS, "/index.html", String(), false, processor);
  });

  // GET /temperature
  server.on("/temperature", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(200, "text/plain", String(last_temp, 2));
  });

  // GET /light
  server.on("/light", HTTP_GET, [](AsyncWebServerRequest* req) {
    req->send(200, "text/plain", String(last_light));
  });

  // GET /value?temperature&light&fire&ht&lt
  server.on("/value", HTTP_GET, [](AsyncWebServerRequest* req) {
    JsonDocument doc;
    bool found = false;

    if (req->hasArg("temperature")) {
      doc["temperature"] = last_temp;        found = true;
    }
    if (req->hasArg("light")) {
      doc["light"]       = last_light;       found = true;
    }
    if (req->hasArg("fire")) {
      doc["fire"]        = (last_temp > 40); found = true;
    }
    if (req->hasArg("ht")) {
      doc["ht"]          = high_threshold;   found = true;
    }
    if (req->hasArg("lt")) {
      doc["lt"]          = low_threshold;    found = true;
    }

    if (!found) {
      req->send(404, "text/plain", "Parametre inconnu");
      return;
    }

    String out;
    serializeJson(doc, out);
    req->send(200, "application/json", out);
  });

  // GET /set?ht=26.5&lt=25.0&cool=on
  server.on("/set", HTTP_GET, [](AsyncWebServerRequest* req) {
    bool found = false;

    if (req->hasArg("ht")) {
      high_threshold = req->arg("ht").toFloat(); found = true;
    }
    if (req->hasArg("lt")) {
      low_threshold  = req->arg("lt").toFloat(); found = true;
    }
    if (req->hasArg("cool")) {
      Serial.println("Cool : " + req->arg("cool")); found = true;
    }

    if (!found) {
      req->send(404, "text/plain", "Parametre inconnu");
      return;
    }
    req->send(200, "text/plain", "OK");
  });

  // POST /target → configure le reporting
  server.on("/target", HTTP_POST, [](AsyncWebServerRequest* req) {
    if (req->hasArg("ip") &&
        req->hasArg("port") &&
        req->hasArg("sp")) {
      target_ip   = req->arg("ip");
      target_port = req->arg("port").toInt();
      target_sp   = req->arg("sp").toInt();
      Serial.printf("Reporting → %s:%d toutes les %ds\n",
                    target_ip.c_str(), target_port, target_sp);
    }
    req->send(LittleFS, "/index.html", String(), false, processor);
  });

  // 404 fallback
  server.onNotFound([](AsyncWebServerRequest* req) {
    req->send(404, "text/plain", "Not found");
  });
}