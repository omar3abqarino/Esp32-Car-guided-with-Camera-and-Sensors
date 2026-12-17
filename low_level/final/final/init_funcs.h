#pragma once

#ifndef INIT_FUNCS_H
#define INIT_FUNCS_H

#include <Arduino.h>
#include <esp_camera.h>
#include <WiFi.h>
#include "board_config.h"

#define CAM_RES FRAMESIZE_240X240
// ===========================
// Enter your WiFi credentials
// ===========================
extern const char *ssid;
extern const char *password;

void startCameraServer();
void setupLedFlash();

bool initCamera();
void initWiFi();



#endif