#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ESPAsyncWebServer.h>
#include <LittleFS.h>

#include "config.h"
#include "sensors.h"
#include "network.h"
#include "webserver.h"
#include "mqtt.h"

const int LED_Light  = 19;
const int LED_Temp   = 14;
const int LED_System = 12;
const int LED_Heater = 21;
const int LightPin   = 33;
const int FAN_PIN    = 27;

OneWire           oneWire(23);
DallasTemperature tempSensor(&oneWire);
WiFiMulti         wifiMulti;
AsyncWebServer    server(80);

float  last_temp  = 0.0;
int    last_light = 0;

float  low_threshold  = 20.0;   // en dessous → HEAT → Bleu
float  high_threshold = 28.0;   // au dessus  → COOL → Rouge  (fire > 28 aussi)

String target_ip   = "";
int    target_port = 1880;
int    target_sp   = 0;

String coolerState = "OFF";
String heaterState = "OFF";
String regulState  = "HALT";
int    fanSpeed    = 0;

void setup() {
  Serial.begin(9600);
  delay(5000);

  setupLEDs();
  setupSensors();
  setupFan();
  setupStrip();
  setupWifi();

  if (!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)) {
    Serial.println("LittleFS Mount Failed");
    return;
  }
  Serial.println("LittleFS mounted successfully");
  listDir(LittleFS, "/", 1);

  setupRoutes();
  server.begin();
  setupMQTT();
  Serial.print("Serveur HTTP démarré sur http://");
  Serial.println(WiFi.localIP());
}

// ─── Loop ───────────────────────────────────────────────
void loop() {
  static unsigned long lastSensorRead = 0;
  static unsigned long lastReport     = 0;
  const  unsigned long SENSOR_PERIOD  = 2000;

  unsigned long now = millis();

  if (now - lastSensorRead >= SENSOR_PERIOD) {
    lastSensorRead = now;
    float temperature = readTemperature();
    int   light       = readLight();
    manageLightLED(light);
    manageTempLED(temperature);
    heartbeatSystemLED();
    regulateTemperature(temperature);
    updateStrip(temperature);
    sendSerialData(temperature, light);
  }

  tickHeartbeat();
  mqttLoop();

  if (target_sp > 0 &&
     (now - lastReport >= (unsigned long)target_sp * 1000)) {
    lastReport = now;
    sendReport();
  }
}
