#pragma once
#include <FS.h>
#include <Arduino.h>

void   listDir(fs::FS &fs, const char *dirname, uint8_t levels);
String processor(const String& var);
void   setupRoutes();
