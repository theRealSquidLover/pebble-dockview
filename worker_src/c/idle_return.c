// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "idle_return.h"

#include "../../common/messages.h"
#include "../../common/settings.h"

#define REPLY_MS 1000

// Change in any axis, in milli-g, that counts as movement. Low enough for a
// button press to nudge the watch past it, but above sensor noise.
#define MOVEMENT 80
#define SAMPLES_PER_UPDATE 25  // One second.

static AppTimer *s_timer;
static bool s_docked;
static uint32_t s_quiet_ms;  // 0 while not running.
static bool s_clock_open;
static bool s_have_rest;
static int s_rest[3];  // Average reading over the previous update.

static void prv_quiet_handler(void *context);

static void prv_schedule(uint32_t ms, AppTimerCallback callback) {
  if (s_timer) {
    app_timer_cancel(s_timer);
  }
  s_timer = app_timer_register(ms, callback, NULL);
}

static void prv_reply_handler(void *context) {
  s_timer = NULL;
  if (!s_clock_open) {
    APP_LOG(APP_LOG_LEVEL_INFO, "worker: left alone, opening the clock again");
    worker_launch_app();
  }
  prv_schedule(s_quiet_ms, prv_quiet_handler);
}

static void prv_quiet_handler(void *context) {
  s_timer = NULL;
  // Ask rather than keep track, so that a missed message can't get this stuck.
  s_clock_open = false;
  AppWorkerMessage message = { 0 };
  app_worker_send_message(MessageAreYouOpen, &message);
  prv_schedule(REPLY_MS, prv_reply_handler);
}

static void prv_accel_handler(AccelData *data, uint32_t num_samples) {
  int sum[3] = { 0 };
  int count = 0;
  bool moved = false;
  for (uint32_t i = 0; i < num_samples; i++) {
    if (data[i].did_vibrate) {
      continue;  // A notification, not a person.
    }
    const int sample[3] = { data[i].x, data[i].y, data[i].z };
    for (int axis = 0; axis < 3; axis++) {
      sum[axis] += sample[axis];
      if (s_have_rest && abs(sample[axis] - s_rest[axis]) > MOVEMENT) {
        moved = true;
      }
    }
    count++;
  }
  if (!count) {
    return;
  }
  for (int axis = 0; axis < 3; axis++) {
    s_rest[axis] = sum[axis] / count;
  }
  s_have_rest = true;
  if (moved) {
    prv_schedule(s_quiet_ms, prv_quiet_handler);
  }
}

static void prv_stop(void) {
  if (!s_quiet_ms) {
    return;
  }
  s_quiet_ms = 0;
  accel_data_service_unsubscribe();
  app_timer_cancel(s_timer);
  s_timer = NULL;
}

// Starts, or restarts with the current setting, unless there is nothing to do.
static void prv_update(void) {
  prv_stop();
  const int minutes = settings_return_minutes();
  if (!s_docked || !minutes) {
    return;
  }
  s_quiet_ms = minutes * 60 * 1000;
  s_have_rest = false;
  accel_data_service_subscribe(SAMPLES_PER_UPDATE, prv_accel_handler);
  accel_service_set_sampling_rate(ACCEL_SAMPLING_25HZ);
  prv_schedule(s_quiet_ms, prv_quiet_handler);
}

void idle_return_set_docked(bool docked) {
  if (docked != s_docked) {
    s_docked = docked;
    prv_update();
  }
}

void idle_return_handle_message(uint16_t type) {
  if (type == MessageOpen) {
    s_clock_open = true;
  } else if (type == MessageClosing && s_quiet_ms) {
    prv_schedule(s_quiet_ms, prv_quiet_handler);
  } else if (type == MessageSettingsChanged) {
    prv_update();
  }
}
