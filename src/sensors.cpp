#include "config.h"
#include "sensors.h"
#include <Adafruit_NeoPixel.h>

#define STRIP_PIN    13
#define STRIP_LEDS   5

static Adafruit_NeoPixel strip(STRIP_LEDS, STRIP_PIN, NEO_GRB + NEO_KHZ800);

void setupLEDs() {
  pinMode(LED_Light,  OUTPUT);
  pinMode(LED_Temp,   OUTPUT);
  pinMode(LED_System, OUTPUT);
  pinMode(LED_Heater, OUTPUT);
  digitalWrite(LED_Light,  LOW);
  digitalWrite(LED_Temp,   LOW);
  digitalWrite(LED_System, LOW);
  digitalWrite(LED_Heater, LOW);
}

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

static unsigned long heartbeatStart  = 0;
static bool          heartbeatActive = false;

void heartbeatSystemLED() {
  if (!heartbeatActive) {
    digitalWrite(LED_System, HIGH);
    heartbeatStart  = millis();
    heartbeatActive = true;
  }
}

void tickHeartbeat() {
  if (heartbeatActive && millis() - heartbeatStart >= 100) {
    digitalWrite(LED_System, LOW);
    heartbeatActive = false;
  }
}

void setupFan() {
  ledcSetup(0, 25000, 8);
  ledcAttachPin(FAN_PIN, 0);
  ledcWrite(0, 0);
}

void setFanSpeed(int speed) {
  fanSpeed = speed;
  ledcWrite(0, speed);
}

void regulateTemperature(float temperature) {
  if (temperature > high_threshold) {
    coolerState = "ON";
    heaterState = "OFF";
    regulState  = "COOL";
    digitalWrite(LED_Light,  HIGH);
    digitalWrite(LED_Heater, LOW);
    // vitesse proportionnelle : +1°C au-dessus du seuil = +25/255, max 255 à +10°C
    float excess = temperature - high_threshold;
    setFanSpeed(constrain((int)(excess / 10.0f * 255), 0, 255));

  } else if (temperature < low_threshold) {
    coolerState = "OFF";
    heaterState = "ON";
    regulState  = "HEAT";
    digitalWrite(LED_Light,  LOW);
    digitalWrite(LED_Heater, HIGH);
    setFanSpeed(0);

  } else {
    coolerState = "OFF";
    heaterState = "OFF";
    regulState  = "HALT";
    digitalWrite(LED_Light,  LOW);
    digitalWrite(LED_Heater, LOW);
    setFanSpeed(0);
  }
}

void setupStrip() {
  strip.begin();
  strip.clear();
  strip.show();
}

void updateStrip(float temperature) {
  uint32_t color;
  if (temperature > high_threshold)
    color = strip.Color(255, 0, 0);   // rouge  → refroidissement
  else if (temperature < low_threshold)
    color = strip.Color(0, 0, 255);   // bleu   → chauffage
  else
    color = strip.Color(0, 255, 0);   // vert   → zone normale

  for (int i = 0; i < STRIP_LEDS; i++) strip.setPixelColor(i, color);
  strip.show();
}
