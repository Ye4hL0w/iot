#pragma once
#include <Arduino.h>

void   setupWifi();
String buildJson();
void   sendSerialData(float temperature, int light);
void   sendReport();
