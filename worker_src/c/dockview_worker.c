#include <pebble_worker.h>

// Opens DockView when the watch goes onto the charger.
//
// Only the unplugged -> plugged transition launches the app, so pressing Back
// while docked closes the clock and it stays closed until the next dock.

static bool s_was_plugged;

static void battery_handler(BatteryChargeState state) {
  APP_LOG(APP_LOG_LEVEL_INFO, "worker: battery %d%% charging=%d plugged=%d",
          state.charge_percent, state.is_charging, state.is_plugged);
  if (state.is_plugged && !s_was_plugged) {
    APP_LOG(APP_LOG_LEVEL_INFO, "worker: docked, launching app");
    worker_launch_app();
  }
  s_was_plugged = state.is_plugged;
}

int main(void) {
  s_was_plugged = battery_state_service_peek().is_plugged;
  battery_state_service_subscribe(battery_handler);
  APP_LOG(APP_LOG_LEVEL_INFO, "worker: started plugged=%d", s_was_plugged);
  worker_event_loop();
  battery_state_service_unsubscribe();
}
