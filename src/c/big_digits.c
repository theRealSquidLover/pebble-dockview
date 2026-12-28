// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "big_digits.h"

#define RADIUS 4

// Widths in a box 228 pixels wide, the long side of the screen.
#define DESIGN_WIDTH 228
#define DIGIT_WIDTH 45
#define COLON_WIDTH 13
#define GAP 7
#define STROKE 13

typedef struct {
  int16_t digit;
  int16_t colon;
  int16_t gap;
  int16_t stroke;
} Sizes;

enum { TOP = 1, UPPER_RIGHT = 2, LOWER_RIGHT = 4, BOTTOM = 8, LOWER_LEFT = 16,
       UPPER_LEFT = 32, MIDDLE = 64 };

static const uint8_t SEGMENTS[10] = {
  TOP | UPPER_RIGHT | LOWER_RIGHT | BOTTOM | LOWER_LEFT | UPPER_LEFT,
  0,  // "1" is a single centred bar.
  TOP | UPPER_RIGHT | MIDDLE | LOWER_LEFT | BOTTOM,
  TOP | UPPER_RIGHT | MIDDLE | LOWER_RIGHT | BOTTOM,
  UPPER_LEFT | MIDDLE | UPPER_RIGHT | LOWER_RIGHT,
  TOP | UPPER_LEFT | MIDDLE | LOWER_RIGHT | BOTTOM,
  TOP | UPPER_LEFT | MIDDLE | LOWER_LEFT | LOWER_RIGHT | BOTTOM,
  TOP | UPPER_RIGHT | LOWER_RIGHT,
  TOP | UPPER_LEFT | UPPER_RIGHT | MIDDLE | LOWER_LEFT | LOWER_RIGHT | BOTTOM,
  TOP | UPPER_LEFT | UPPER_RIGHT | MIDDLE | LOWER_RIGHT | BOTTOM,
};

static void prv_bar(GContext *ctx, int16_t x, int16_t y, int16_t w, int16_t h) {
  graphics_fill_rect(ctx, GRect(x, y, w, h), RADIUS, GCornersAll);
}

static void prv_digit(GContext *ctx, int digit, int16_t x, int16_t y, int16_t h,
                      const Sizes *sizes) {
  const int16_t w = sizes->digit;
  const int16_t stroke = sizes->stroke;
  const int16_t right = x + w - stroke;
  const int16_t middle = y + (h - stroke) / 2;
  const int16_t bottom = y + h - stroke;
  const int16_t half = middle + stroke - y;  // Halves overlap at the middle bar.
  const uint8_t on = SEGMENTS[digit];
  if (digit == 1) prv_bar(ctx, x + (w - stroke) / 2, y, stroke, h);
  if (on & TOP) prv_bar(ctx, x, y, w, stroke);
  if (on & MIDDLE) prv_bar(ctx, x, middle, w, stroke);
  if (on & BOTTOM) prv_bar(ctx, x, bottom, w, stroke);
  if (on & UPPER_LEFT) prv_bar(ctx, x, y, stroke, half);
  if (on & UPPER_RIGHT) prv_bar(ctx, right, y, stroke, half);
  if (on & LOWER_LEFT) prv_bar(ctx, x, middle, stroke, y + h - middle);
  if (on & LOWER_RIGHT) prv_bar(ctx, right, middle, stroke, y + h - middle);
}

void big_digits_draw(GContext *ctx, const char *text, GRect box) {
  const Sizes sizes = {
    .digit = DIGIT_WIDTH * box.size.w / DESIGN_WIDTH,
    .colon = COLON_WIDTH * box.size.w / DESIGN_WIDTH,
    .gap = GAP * box.size.w / DESIGN_WIDTH,
    .stroke = STROKE * box.size.w / DESIGN_WIDTH,
  };
  int16_t width = -sizes.gap;
  for (const char *c = text; *c; c++) {
    width += (*c == ':' ? sizes.colon : sizes.digit) + sizes.gap;
  }
  int16_t x = box.origin.x + (box.size.w - width) / 2;
  const int16_t y = box.origin.y;
  const int16_t h = box.size.h;
  for (const char *c = text; *c; c++) {
    if (*c == ':') {
      prv_bar(ctx, x, y + h * 3 / 10 - sizes.colon / 2, sizes.colon, sizes.colon);
      prv_bar(ctx, x, y + h * 7 / 10 - sizes.colon / 2, sizes.colon, sizes.colon);
      x += sizes.colon + sizes.gap;
    } else if (*c >= '0' && *c <= '9') {
      prv_digit(ctx, *c - '0', x, y, h, &sizes);
      x += sizes.digit + sizes.gap;
    }
  }
}
