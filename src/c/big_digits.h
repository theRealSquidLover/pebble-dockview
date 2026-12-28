// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <pebble.h>

// Draws a time such as "12:34" centred in `box`, as tall as the box and with
// widths scaled to it, so that both layouts share one typeface. Pebble's largest
// system font is too small to fill the screen sideways.
void big_digits_draw(GContext *ctx, const char *text, GRect box);
