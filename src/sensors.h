#pragma once

void  setupLEDs();
void  setupSensors();
float readTemperature();
int   readLight();
void  manageLightLED(int lightValue);
void  manageTempLED(float temperature);
void  heartbeatSystemLED();
void  tickHeartbeat();
void  setupFan();
void  setFanSpeed(int speed);
void  regulateTemperature(float temperature);
void  setupStrip();
void  updateStrip(float temperature);
