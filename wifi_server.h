#pragma once
#include <Arduino.h>

extern String wifiIP;

void setupWifiAndServer();
void handleClient();
