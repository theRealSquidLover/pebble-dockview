// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <pebble.h>

// The order is saved on the watch and sent by the phone, so only add at the end.
typedef enum {
  TimeFontBlock = 0,
  TimeFontMono,
  TimeFontSerif,
  TimeFontCount,
} TimeFont;

// Draws a time such as "12:34" centred in `box`, as large as its width allows.
void time_font_draw(GContext *ctx, const char *text, GRect box, TimeFont font);

// Frees the font loaded by drawing, if any.
void time_font_unload(void);
