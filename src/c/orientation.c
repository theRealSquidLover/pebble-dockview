// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "orientation.h"

#define PERSIST_KEY 2  // Key 1 is CHARGE_MODEL_PERSIST_KEY.
#define SAMPLES_PER_UPDATE 10

// Gravity along the screen, in milli-g, needed to trust a reading. Below this
// the watch is lying nearly flat and keeps the layout it had.
#define MIN_GRAVITY 500
// How much one axis must beat the other, so that 45 degrees doesn't flicker.
#define MARGIN 200

static OrientationHandler s_handler;
static Orientation s_current;
static Orientation s_candidate;

static Orientation prv_classify(int x, int y) {
  if (abs(x) >= MIN_GRAVITY && abs(x) >= abs(y) + MARGIN) {
    return x < 0 ? OrientationRightUp : OrientationLeftUp;
  }
  if (abs(y) >= MIN_GRAVITY && abs(y) >= abs(x) + MARGIN) {
    return y < 0 ? OrientationTopUp : OrientationBottomUp;
  }
  return s_current;
}

static void prv_accel_handler(AccelData *data, uint32_t num_samples) {
  int x = 0;
  int y = 0;
  int count = 0;
  for (uint32_t i = 0; i < num_samples; i++) {
    if (!data[i].did_vibrate) {
      x += data[i].x;
      y += data[i].y;
      count++;
    }
  }
  if (!count) {
    return;
  }
  // Two updates in a row must agree, so handling the watch doesn't turn it.
  const Orientation seen = prv_classify(x / count, y / count);
  const bool settled = seen == s_candidate;
  s_candidate = seen;
  if (settled && seen != s_current) {
    APP_LOG(APP_LOG_LEVEL_INFO, "app: orientation=%d x=%d y=%d", seen, x / count, y / count);
    s_current = seen;
    persist_write_int(PERSIST_KEY, seen);
    s_handler(seen);
  }
}

Orientation orientation_subscribe(OrientationHandler handler) {
  s_handler = handler;
  const int32_t saved = persist_read_int(PERSIST_KEY);  // 0 if never saved.
  s_current = saved >= OrientationTopUp && saved <= OrientationLeftUp ? saved : OrientationTopUp;
  s_candidate = s_current;
  accel_data_service_subscribe(SAMPLES_PER_UPDATE, prv_accel_handler);
  accel_service_set_sampling_rate(ACCEL_SAMPLING_10HZ);
  return s_current;
}

void orientation_unsubscribe(void) {
  accel_data_service_unsubscribe();
}
