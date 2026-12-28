#include "big_digits.h"

#define DIGIT_WIDTH 45
#define COLON_WIDTH 13
#define GAP 7
#define STROKE 13
#define RADIUS 4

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

static void prv_digit(GContext *ctx, int digit, int16_t x, int16_t y, int16_t h) {
  const int16_t right = x + DIGIT_WIDTH - STROKE;
  const int16_t middle = y + (h - STROKE) / 2;
  const int16_t bottom = y + h - STROKE;
  const int16_t half = middle + STROKE - y;  // Halves overlap at the middle bar.
  const uint8_t on = SEGMENTS[digit];
  if (digit == 1) prv_bar(ctx, x + (DIGIT_WIDTH - STROKE) / 2, y, STROKE, h);
  if (on & TOP) prv_bar(ctx, x, y, DIGIT_WIDTH, STROKE);
  if (on & MIDDLE) prv_bar(ctx, x, middle, DIGIT_WIDTH, STROKE);
  if (on & BOTTOM) prv_bar(ctx, x, bottom, DIGIT_WIDTH, STROKE);
  if (on & UPPER_LEFT) prv_bar(ctx, x, y, STROKE, half);
  if (on & UPPER_RIGHT) prv_bar(ctx, right, y, STROKE, half);
  if (on & LOWER_LEFT) prv_bar(ctx, x, middle, STROKE, y + h - middle);
  if (on & LOWER_RIGHT) prv_bar(ctx, right, middle, STROKE, y + h - middle);
}

void big_digits_draw(GContext *ctx, const char *text, GRect box) {
  int16_t width = -GAP;
  for (const char *c = text; *c; c++) {
    width += (*c == ':' ? COLON_WIDTH : DIGIT_WIDTH) + GAP;
  }
  int16_t x = box.origin.x + (box.size.w - width) / 2;
  const int16_t y = box.origin.y;
  const int16_t h = box.size.h;
  for (const char *c = text; *c; c++) {
    if (*c == ':') {
      prv_bar(ctx, x, y + h * 3 / 10 - COLON_WIDTH / 2, COLON_WIDTH, COLON_WIDTH);
      prv_bar(ctx, x, y + h * 7 / 10 - COLON_WIDTH / 2, COLON_WIDTH, COLON_WIDTH);
      x += COLON_WIDTH + GAP;
    } else if (*c >= '0' && *c <= '9') {
      prv_digit(ctx, *c - '0', x, y, h);
      x += DIGIT_WIDTH + GAP;
    }
  }
}
