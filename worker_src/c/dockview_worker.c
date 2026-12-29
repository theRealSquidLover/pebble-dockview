// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include <pebble_worker.h>

#include "../../common/charge_model.h"
#include "../../common/messages.h"
#include "idle_return.h"

// Opens DockView when the watch goes onto the charger.
//
// Closing the clock while docked keeps it closed until the watch has been left
// alone for a while; see idle_return.h.
//
// It also times the charge, because it keeps running when the clock is closed.

static bool s_was_plugged;
static ChargeModel s_model;
static AppTimer *s_heartbeat;
static uint32_t s_last_time;

static void load_model(void) {
  charge_model_restore(&s_model,
                       persist_read_data(CHARGE_MODEL_PERSIST_KEY, &s_model, sizeof(s_model)));
  // Rises may have been missed while the worker wasn't running.
  s_model.charging = false;
  s_model.step = 0;
}

static void update_model(BatteryChargeState state) {
  const uint32_t now = time(NULL);
  if (!charge_clock_check(&s_last_time, now)) {
    s_model.timed_since = 0;
    if (state.is_charging) s_model.charging = false;
  }
  if (!charge_model_update(&s_model, state.charge_percent, state.is_charging, now)) {
    return;
  }
  if (persist_write_data(CHARGE_MODEL_PERSIST_KEY, &s_model, sizeof(s_model)) !=
      (int)sizeof(s_model)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "worker: failed to save charge model");
    return;
  }
  // Tell the clock, if it is open, to read the model again.
  AppWorkerMessage message = { 0 };
  app_worker_send_message(MessageModelChanged, &message);
}

static void heartbeat(void *context) {
  s_heartbeat = NULL;
  const BatteryChargeState state = battery_state_service_peek();
  update_model(state);
  if (state.is_charging) {
    s_heartbeat = app_timer_register(60000, heartbeat, NULL);
  }
}

static void monitor_charge(BatteryChargeState state) {
  if (state.is_charging && !s_heartbeat) {
    s_heartbeat = app_timer_register(60000, heartbeat, NULL);
  } else if (!state.is_charging && s_heartbeat) {
    app_timer_cancel(s_heartbeat);
    s_heartbeat = NULL;
  }
  update_model(state);
}

static void battery_handler(BatteryChargeState state) {
  APP_LOG(APP_LOG_LEVEL_INFO, "worker: battery %d%% charging=%d plugged=%d",
          state.charge_percent, state.is_charging, state.is_plugged);
  monitor_charge(state);
  if (state.is_plugged && !s_was_plugged) {
    APP_LOG(APP_LOG_LEVEL_INFO, "worker: docked, launching app");
    worker_launch_app();
  }
  s_was_plugged = state.is_plugged;
  idle_return_set_docked(state.is_plugged);
}

static void message_handler(uint16_t type, AppWorkerMessage *message) {
  if (type == MessageResetHistory) {
    ChargeModel fresh;
    charge_model_init(&fresh);
    if (persist_write_data(CHARGE_MODEL_PERSIST_KEY, &fresh, sizeof(fresh)) == sizeof(fresh)) {
      s_model = fresh;
      monitor_charge(battery_state_service_peek());
      AppWorkerMessage reply = { 0 };
      app_worker_send_message(MessageHistoryReset, &reply);
    }
    return;
  }
  idle_return_handle_message(type);
}

int main(void) {
  const BatteryChargeState state = battery_state_service_peek();
  s_was_plugged = state.is_plugged;
  load_model();
  monitor_charge(state);
  app_worker_message_subscribe(message_handler);
  idle_return_set_docked(s_was_plugged);
  battery_state_service_subscribe(battery_handler);
  APP_LOG(APP_LOG_LEVEL_INFO, "worker: started plugged=%d", s_was_plugged);
  worker_event_loop();
  if (s_heartbeat) app_timer_cancel(s_heartbeat);
  battery_state_service_unsubscribe();
  idle_return_set_docked(false);
  app_worker_message_unsubscribe();
}
