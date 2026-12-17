#ifndef ROI_DETECTTION_H
#define ROI_DETECTION_H

#include "esp_camera.h"

#define THRESHOLD 30.0f


struct MazeVisionResult {
    bool wall_ahead;
    float front_diff; // Difference from floor (useful for proportional slowing)
    float floor_ref;  // Current baseline floor brightness
    bool valid;  // false = can't tell, don't treat as clear
    // bool open_left;
    // bool open_right;
};

float get_roi_mean(const uint8_t* buf, int width, int x0, int y0, int x1, int y1);
MazeVisionResult analyze_maze(camera_fb_t* fb);



#endif