#ifndef INIT_FUNCS_H
#define INIT_FUNCS_H

#include <Arduino.h>
#include "esp_camera.h"

#define CAM_RES FRAMESIZE_240X240
// ===========================
// Enter your WiFi credentials
// ===========================
const char *ssid = "aa's Galaxy S10";
const char *password = "12345678";


bool cameraOk = false;

void startCameraServer();
void setupLedFlash();


#endif