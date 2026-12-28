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

static void load_model(void) {
  if (persist_read_data(CHARGE_MODEL_PERSIST_KEY, &s_model, sizeof(s_model)) != sizeof(s_model) ||
      s_model.version != CHARGE_MODEL_VERSION) {
    charge_model_init(&s_model);
  }
  // Rises may have been missed while the worker wasn't running.
  s_model.charging = false;
  s_model.step = 0;
}

static void update_model(BatteryChargeState state) {
  if (!charge_model_update(&s_model, state.charge_percent, state.is_charging, time(NULL))) {
    return;
  }
  persist_write_data(CHARGE_MODEL_PERSIST_KEY, &s_model, sizeof(s_model));
  // Tell the clock, if it is open, to read the model again.
  AppWorkerMessage message = { 0 };
  app_worker_send_message(MessageModelChanged, &message);
}

static void battery_handler(BatteryChargeState state) {
  APP_LOG(APP_LOG_LEVEL_INFO, "worker: battery %d%% charging=%d plugged=%d",
          state.charge_percent, state.is_charging, state.is_plugged);
  update_model(state);
  if (state.is_plugged && !s_was_plugged) {
    APP_LOG(APP_LOG_LEVEL_INFO, "worker: docked, launching app");
    worker_launch_app();
  }
  s_was_plugged = state.is_plugged;
  idle_return_set_docked(state.is_plugged);
}

static void message_handler(uint16_t type, AppWorkerMessage *message) {
  idle_return_handle_message(type);
}

int main(void) {
  const BatteryChargeState state = battery_state_service_peek();
  s_was_plugged = state.is_plugged;
  load_model();
  update_model(state);
  app_worker_message_subscribe(message_handler);
  idle_return_set_docked(s_was_plugged);
  battery_state_service_subscribe(battery_handler);
  APP_LOG(APP_LOG_LEVEL_INFO, "worker: started plugged=%d", s_was_plugged);
  worker_event_loop();
  battery_state_service_unsubscribe();
  idle_return_set_docked(false);
  app_worker_message_unsubscribe();
}
