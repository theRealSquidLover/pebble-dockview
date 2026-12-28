// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "time_font.h"

#include "big_digits.h"

typedef struct {
  uint32_t resource;
  // Digit height, and the empty space above digits in the line, in pixels.
  int16_t height;
  int16_t top;
} FontSize;

// Indexed by font, then upright or sideways. Sizes make every digit DIGIT_CELL
// wide; see resources/fonts/README.md.
static const FontSize SIZES[TimeFontCount][2] = {
  [TimeFontMono] = {
    { RESOURCE_ID_FONT_MONO_86, 54, 32 },
    { RESOURCE_ID_FONT_MONO_100, 62, 38 },
  },
  [TimeFontSerif] = {
    { RESOURCE_ID_FONT_SERIF_75, 54, 21 },
    { RESOURCE_ID_FONT_SERIF_88, 64, 24 },
  },
};

static const int16_t DIGIT_CELL[2] = { 43, 50 };
static const int16_t COLON_CELL[2] = { 24, 26 };

static GFont s_font;
static uint32_t s_resource;

void time_font_unload(void) {
  if (s_font) {
    fonts_unload_custom_font(s_font);
    s_font = NULL;
    s_resource = 0;
  }
}

void time_font_draw(GContext *ctx, const char *text, GRect box, TimeFont font) {
  if (font == TimeFontBlock) {
    big_digits_draw(ctx, text, box);
    return;
  }
  const int sideways = box.size.w > 200;
  const FontSize *size = &SIZES[font][sideways];
  if (s_resource != size->resource) {
    time_font_unload();
    s_font = fonts_load_custom_font(resource_get_handle(size->resource));
    s_resource = size->resource;
  }
  int16_t width = 0;
  for (const char *c = text; *c; c++) {
    width += *c == ':' ? COLON_CELL[sideways] : DIGIT_CELL[sideways];
  }
  int16_t x = box.origin.x + (box.size.w - width) / 2;
  const int16_t y = box.origin.y + (box.size.h - size->height) / 2 - size->top;
  for (const char *c = text; *c; c++) {
    const int16_t cell = *c == ':' ? COLON_CELL[sideways] : DIGIT_CELL[sideways];
    const char one[2] = { *c, '\0' };
    // Wider than the cell, so that rounding can't push the character out.
    graphics_draw_text(ctx, one, s_font, GRect(x - 20, y, cell + 40, 130),
                       GTextOverflowModeFill, GTextAlignmentCenter, NULL);
    x += cell;
  }
}
