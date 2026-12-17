#include "roi_detection.h"
#include <math.h>

namespace {

constexpr NormalizedRect kFloorRoi = {0.35f, 0.78f, 0.65f, 0.96f};
constexpr NormalizedRect kFrontRoi = {0.30f, 0.35f, 0.70f, 0.65f};
constexpr NormalizedRect kSceneRoi = {0.10f, 0.15f, 0.90f, 0.90f};

// Max consecutive frames to reuse an old floor reading. Tune for your frame rate.
constexpr int kMaxFloorAge = 5;

float last_floor_ref = 0.0f;
int floor_age = kMaxFloorAge + 1;  // no floor reading yet

}  // namespace

RoiStats sample_roi_normalized(
    const uint8_t* buf,
    int width,
    int height,
    const NormalizedRect& box,
    int step
) {
  if (!buf || width <= 0 || height <= 0 || step < 1) {
    return {0.0f, 0.0f};
  }

  int px0 = static_cast<int>(box.x0 * width);
  int py0 = static_cast<int>(box.y0 * height);
  int px1 = static_cast<int>(box.x1 * width);
  int py1 = static_cast<int>(box.y1 * height);

  if (px0 < 0) px0 = 0;
  if (py0 < 0) py0 = 0;
  if (px1 > width) px1 = width;
  if (py1 > height) py1 = height;
  if (px1 <= px0 || py1 <= py0) {
    return {0.0f, 0.0f};
  }

  uint32_t sum = 0;
  int count = 0;
  int glare_pixels = 0;

  for (int y = py0; y < py1; y += step) {
    int row_offset = y * width;
    for (int x = px0; x < px1; x += step) {
      uint8_t val = buf[row_offset + x];
      sum += val;
      if (val >= static_cast<uint8_t>(ROI_GLARE_PIXEL_THRESH)) {
        glare_pixels++;
      }
      count++;
    }
  }

  if (count == 0) {
    return {0.0f, 0.0f};
  }

  return {
      static_cast<float>(sum) / static_cast<float>(count),
      static_cast<float>(glare_pixels) / static_cast<float>(count)
  };
}

bool is_localized_glare(const RoiStats& roi, float scene_mean) {
  bool roi_has_heavy_glare =
      (roi.glare_ratio >= ROI_LOCAL_GLARE_RATIO_THRESH) || (roi.mean >= 230.0f);
  bool whole_scene_is_bright = (scene_mean >= ROI_SCENE_BRIGHT_MEAN_THRESH);
  return roi_has_heavy_glare && !whole_scene_is_bright;
}

MazeVisionResult analyze_maze(camera_fb_t* fb) {
  MazeVisionResult res = {};  // valid == false
  if (!fb || !fb->buf || fb->format != PIXFORMAT_GRAYSCALE ||
      fb->width == 0 || fb->height == 0 ||
      fb->len < fb->width * fb->height) {
    return res;
  }

  const int W = fb->width;
  const int H = fb->height;

  RoiStats floor_stats = sample_roi_normalized(fb->buf, W, H, kFloorRoi, 2);
  RoiStats front_stats = sample_roi_normalized(fb->buf, W, H, kFrontRoi, 2);
  RoiStats scene_stats = sample_roi_normalized(fb->buf, W, H, kSceneRoi, 4);

  if (!is_localized_glare(floor_stats, scene_stats.mean)) {
    last_floor_ref = floor_stats.mean;
    floor_age = 0;
  } else if (floor_age <= kMaxFloorAge) {
    floor_age++;
  }

  if (floor_age > kMaxFloorAge ||
      is_localized_glare(front_stats, scene_stats.mean)) {
    return res;  // unknown
  }

  res.valid = true;
  res.floor_ref = last_floor_ref;
  res.front_diff = fabsf(front_stats.mean - last_floor_ref);
  res.wall_ahead = res.front_diff > static_cast<float>(ROI_DIFF_THRESH);
  return res;
}