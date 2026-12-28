// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "rotated.h"

// Copies the frame buffer into the columns of `scene` starting at `offset_x`.
static bool prv_copy_out(GContext *ctx, GSize screen, uint8_t *scene, GSize size,
                         int16_t offset_x) {
  GBitmap *frame = graphics_capture_frame_buffer(ctx);
  if (!frame) {
    return false;
  }
  const int16_t rows = size.h < screen.h ? size.h : screen.h;
  const int16_t columns = size.w - offset_x < screen.w ? size.w - offset_x : screen.w;
  for (int16_t y = 0; y < rows; y++) {
    const GBitmapDataRowInfo row = gbitmap_get_data_row_info(frame, y);
    // Rows of a round screen only have the pixels from min_x to max_x.
    const int16_t end = row.max_x + 1 < columns ? row.max_x + 1 : columns;
    if (end > row.min_x) {
      memcpy(scene + y * size.w + offset_x + row.min_x, row.data + row.min_x, end - row.min_x);
    }
  }
  graphics_release_frame_buffer(ctx, frame);
  return true;
}

static bool prv_copy_back(GContext *ctx, GSize screen, const uint8_t *scene, GSize size,
                          Orientation orientation) {
  GBitmap *frame = graphics_capture_frame_buffer(ctx);
  if (!frame) {
    return false;
  }
  for (int16_t y = 0; y < screen.h; y++) {
    const GBitmapDataRowInfo row = gbitmap_get_data_row_info(frame, y);
    for (int16_t x = row.min_x; x <= row.max_x; x++) {
      int16_t from_x;
      int16_t from_y;
      switch (orientation) {
        case OrientationRightUp:
          from_x = y;
          from_y = screen.w - 1 - x;
          break;
        case OrientationLeftUp:
          from_x = screen.h - 1 - y;
          from_y = x;
          break;
        default:  // OrientationBottomUp
          from_x = screen.w - 1 - x;
          from_y = screen.h - 1 - y;
          break;
      }
      row.data[x] = scene[from_y * size.w + from_x];
    }
  }
  graphics_release_frame_buffer(ctx, frame);
  return true;
}

bool rotated_draw(GContext *ctx, GSize screen, Orientation orientation, SceneDraw draw) {
  if (orientation == OrientationTopUp) {
    draw(ctx, screen, 0);
    return true;
  }
  const bool sideways = orientation != OrientationBottomUp;
  const GSize size = sideways ? GSize(screen.h, screen.w) : screen;
  uint8_t *scene = malloc(size.w * size.h);
  if (!scene) {
    return false;
  }
  // The corners of a round screen are never copied out.
  memset(scene, GColorBlackARGB8, size.w * size.h);
  draw(ctx, size, 0);
  bool ok = prv_copy_out(ctx, screen, scene, size, 0);
  if (ok && size.w > screen.w) {
    const int16_t offset_x = size.w - screen.w;
    draw(ctx, size, offset_x);
    ok = prv_copy_out(ctx, screen, scene, size, offset_x);
  }
  ok = ok && prv_copy_back(ctx, screen, scene, size, orientation);
  free(scene);
  return ok;
}
