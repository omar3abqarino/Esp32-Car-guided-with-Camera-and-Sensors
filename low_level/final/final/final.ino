#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include "roi_detection.h"
#include "init_funcs.h"

// ===========================
// Select camera model in board_config.h
// ===========================
#include "board_config.h"


void setup() {

  // initializing the serial connection (optional)
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();

  // initialization
  cameraOk = initCamera();
  initWiFi();


  if (cameraOk) startCameraServer();

  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  if (cameraOk) {
    Serial.print("Camera: http://");
    Serial.println(WiFi.localIP());
  }
}

void loop() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
      Serial.println("Camera capture failed");
      return;
  }

  MazeVisionResult vision = analyze_maze(fb);

  if(!vision.valid){
    // invalid frame
    esp_camera_fb_return(fb);
  } else if (vision.wall_ahead) {
    // slowing down
    Serial.println("Wall detected! Stopping or turning...");
  } else{
    // no wall ahead, go fast mcqueen
  }
  Serial.println(vision.wall_ahead);
  Serial.println(vision.front_diff);

  esp_camera_fb_return(fb);

  // Put non-blocking sensor code here (use millis() timers, no long delay())
}