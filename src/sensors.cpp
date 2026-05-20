#include "config.h"
#include "sensors.h"

void setupLEDs() {
  pinMode(LED_Light,  OUTPUT);
  pinMode(LED_Temp,   OUTPUT);
  pinMode(LED_System, OUTPUT);
  digitalWrite(LED_Light,  LOW);
  digitalWrite(LED_Temp,   LOW);
  digitalWrite(LED_System, LOW);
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
