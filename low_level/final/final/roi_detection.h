#include <stdint.h>
#include "esp_camera.h"

struct NormalizedRect {
  float x0;
  float y0;
  float x1;
  float y1;
};

struct RoiStats {
  float mean;
  float glare_ratio;  // Fraction of sampled pixels >= GLARE_PIXEL_THRESH
};

struct MazeVisionResult {
  float floor_ref;
  float front_diff;
  bool wall_ahead;
  bool valid;
};

// Tuning defaults (can be overridden via build flags or before including this header)
#ifndef ROI_GLARE_PIXEL_THRESH
#define ROI_GLARE_PIXEL_THRESH 230
#endif

#ifndef ROI_LOCAL_GLARE_RATIO_THRESH
#define ROI_LOCAL_GLARE_RATIO_THRESH 0.20f
#endif

#ifndef ROI_SCENE_BRIGHT_MEAN_THRESH
#define ROI_SCENE_BRIGHT_MEAN_THRESH 195.0f
#endif

#ifndef ROI_DIFF_THRESH
#ifdef THRESHOLD
#define ROI_DIFF_THRESH THRESHOLD
#else
#define ROI_DIFF_THRESH 35.0f
#endif
#endif

// Computes mean brightness and glare pixel ratio over a normalized [0.0..1.0] box
RoiStats sample_roi_normalized(
    const uint8_t* buf,
    int width,
    int height,
    const NormalizedRect& box,
    int step = 2
);

// Returns true if an ROI looks like localized glare rather than a uniformly bright scene
bool is_localized_glare(const RoiStats& roi, float scene_mean);

// Analyzes a camera frame buffer to estimate floor reference and front wall presence
MazeVisionResult analyze_maze(camera_fb_t* fb);