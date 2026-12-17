#include <stdint.h>
#include "roi_detection.h"
#include "esp_camera.h"
#include "init_funcs.h"
#include <math.h>

// Computes average brightness in a rectangular ROI (steps by 2 for 4x speed)
float get_roi_mean(const uint8_t* buf, int width, int x0, int y0, int x1, int y1) {
    uint32_t sum = 0;
    int count = 0;
    for (int y = y0; y < y1; y += 2) {
        int row_offset = y * width;
        for (int x = x0; x < x1; x += 2) {
            sum += buf[row_offset + x];
            count++;
        }
    }
    return (count > 0) ? (float)sum / count : 0.0f;
}

MazeVisionResult analyze_maze(camera_fb_t* fb) {    
    const int W = resolution[CAM_RES].width;
    const uint8_t* buf = fb->buf;

    // 1. Live floor reference directly in front of the robot
    float floor_ref = get_roi_mean(buf, W, 90, 200, 150, 230);

    // 2. Sample front look-ahead zone
    float front_val = get_roi_mean(buf, W, 80, 90, 160, 150);

    // --- Side opening ROIs (commented out for now) ---
    // float left_val  = get_roi_mean(buf, W, 10, 130, 45, 190);
    // float right_val = get_roi_mean(buf, W, 195, 130, 230, 190);

    // 3. Compare front against live floor reference (tune between 25.0 and 45.0)
    const float DIFF_THRESH = THRESHOLD;

    MazeVisionResult res;
    res.floor_ref  = floor_ref;
    res.front_diff = fabsf(front_val - floor_ref);
    res.wall_ahead = (res.front_diff > DIFF_THRESH);

    // --- Side opening checks (commented out for now) ---
    // res.open_left  = (fabsf(left_val - floor_ref) < DIFF_THRESH);
    // res.open_right = (fabsf(right_val - floor_ref) < DIFF_THRESH);

    return res;
}
