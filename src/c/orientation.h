// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <pebble.h>

// Which edge of the watch is pointing up.
typedef enum {
  OrientationTopUp = 0,
  OrientationRightUp,
  OrientationBottomUp,
  OrientationLeftUp,
} Orientation;

typedef void (*OrientationHandler)(Orientation orientation);

// Follows gravity and calls the handler when a different edge settles on top.
// Returns the orientation to start with, which is the one last seen.
Orientation orientation_subscribe(OrientationHandler handler);
void orientation_unsubscribe(void);
