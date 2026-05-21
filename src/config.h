#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiMulti.h>
#include <ESPAsyncWebServer.h>
#include <OneWire.h>
#include <DallasTemperature.h>

#define FORMAT_LITTLEFS_IF_FAILED true
#define FIRE_THRESHOLD 30.0f   

extern const int LED_Light;
extern const int LED_Temp;
extern const int LED_System;
extern const int LightPin;

extern OneWire            oneWire;
extern DallasTemperature  tempSensor;
extern WiFiMulti          wifiMulti;
extern AsyncWebServer     server;

extern float  last_temp;
extern int    last_light;

extern float  low_threshold;
extern float  high_threshold;

extern String target_ip;
extern int    target_port;
extern int    target_sp;

extern String coolerState;
extern String heaterState;
extern String regulState;

extern const int FAN_PIN;
extern const int LED_Heater;
extern int fanSpeed;
