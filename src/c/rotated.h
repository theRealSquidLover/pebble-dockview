// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <pebble.h>

#include "orientation.h"

// Draws a scene as if the screen origin were moved right by `offset_x`.
typedef void (*SceneDraw)(GContext *ctx, GSize size, int16_t offset_x);

// Draws a full-screen scene turned so that it reads upright. Pebble can't
// rotate what an app draws, so the scene is drawn normally, copied out of the
// frame buffer and written back turned. A sideways scene is wider than the
// screen, so it is drawn in two parts. Returns false if memory ran out.
//
// The layer must cover the whole screen and its window must not be animating.
bool rotated_draw(GContext *ctx, GSize screen, Orientation orientation, SceneDraw draw);
