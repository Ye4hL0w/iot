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

// --- Moyenne glissante sur les 5 dernières lectures ---
#define TEMP_BUF_SIZE 5
static float tempBuf[TEMP_BUF_SIZE] = {0};
static int   tempBufIdx             = 0;
static bool  tempBufFull            = false;

float readTemperature() {
  tempSensor.requestTemperatures();
  float raw = tempSensor.getTempCByIndex(0);

  // Remplissage du buffer circulaire
  tempBuf[tempBufIdx] = raw;
  tempBufIdx = (tempBufIdx + 1) % TEMP_BUF_SIZE;
  if (tempBufIdx == 0) tempBufFull = true;

  // Calcul de la moyenne sur les valeurs disponibles
  int   count = tempBufFull ? TEMP_BUF_SIZE : tempBufIdx;
  float sum   = 0;
  for (int i = 0; i < count; i++) sum += tempBuf[i];
  return sum / count;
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
  // --- Incendie : priorité absolue (LED 2 allumée + fan coupé) ---
  if (temperature > FIRE_THRESHOLD) {
    coolerState = "OFF";
    heaterState = "OFF";
    regulState  = "FIRE";
    setFanSpeed(0);                    // on coupe le fan
    digitalWrite(LED_Temp,   HIGH);   // LED 2 = alerte incendie
    digitalWrite(LED_Light,  LOW);
    digitalWrite(LED_Heater, LOW);
    return;
  }

  // Hors incendie : LED 2 éteinte, régulation normale
  digitalWrite(LED_Temp, LOW);

  if (temperature > high_threshold) {
    coolerState = "ON";
    heaterState = "OFF";
    regulState  = "COOL";
    digitalWrite(LED_Light,  HIGH);   // LED clim (verte)
    digitalWrite(LED_Heater, LOW);
    float excess = temperature - high_threshold;
    setFanSpeed(constrain((int)(excess / 10.0f * 255), 0, 255));

  } else if (temperature < low_threshold) {
    coolerState = "OFF";
    heaterState = "ON";
    regulState  = "HEAT";
    digitalWrite(LED_Light,  LOW);
    digitalWrite(LED_Heater, HIGH);   // LED radiateur (rouge)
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
    color = strip.Color(255, 0, 0);  
  else if (temperature < low_threshold)
    color = strip.Color(0, 0, 255);   
  else
    color = strip.Color(0, 255, 0);   // vert = zone normale

  for (int i = 0; i < STRIP_LEDS; i++) strip.setPixelColor(i, color);
  strip.show();
}
