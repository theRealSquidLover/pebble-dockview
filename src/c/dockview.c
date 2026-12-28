#include <pebble.h>

#include "../../common/charge_model.h"

// Full-screen clock shown while the watch charges.

#define BAR_HEIGHT 10
#define BAR_MARGIN 20

static Window *s_window;
static Layer *s_canvas;
static BatteryChargeState s_battery;
static bool s_auto_launched;
static ChargeModel s_model;

static void load_model(void) {
  if (persist_read_data(CHARGE_MODEL_PERSIST_KEY, &s_model, sizeof(s_model)) != sizeof(s_model) ||
      s_model.version != CHARGE_MODEL_VERSION) {
    charge_model_init(&s_model);
  }
}

static void draw_centered(GContext *ctx, const char *text, const char *font_key,
                          GRect box) {
  graphics_draw_text(ctx, text, fonts_get_system_font(font_key), box,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

// Writes the time until full, or nothing when not charging.
static void format_estimate(char *text, size_t size, time_t now) {
  text[0] = '\0';
  if (!s_battery.is_charging) {
    return;
  }
  if (s_battery.charge_percent >= 100) {
    snprintf(text, size, "Almost full");
    return;
  }
  const ChargeEstimate estimate =
      charge_model_estimate(&s_model, s_battery.charge_percent, now);
  if (!estimate.known) {
    snprintf(text, size, "Estimating...");
    return;
  }
  // Round to 5 minutes, or 10 from an hour up, to not promise more than we know.
  // A lower bound rounds down, so that "Over" stays true.
  int minutes = estimate.seconds / 60;
  const int unit = minutes < 58 ? 5 : 10;
  if (minutes >= 5) {
    minutes = (minutes + (estimate.lower_bound ? 0 : unit / 2)) / unit * unit;
  }
  const char *prefix = estimate.lower_bound ? "Over" : "About";
  if (minutes < 5) {
    snprintf(text, size, estimate.lower_bound ? "A few min left" : "Under 5 min left");
  } else if (minutes < 60) {
    snprintf(text, size, "%s %d min left", prefix, minutes);
  } else if (minutes % 60 == 0) {
    snprintf(text, size, "%s %d h left", prefix, minutes / 60);
  } else {
    snprintf(text, size, "%s %d h %d min left", prefix, minutes / 60, minutes % 60);
  }
}

static void canvas_update(Layer *layer, GContext *ctx) {
  const GRect bounds = layer_get_bounds(layer);
  const int16_t w = bounds.size.w;
  const int16_t mid = bounds.size.h / 2;

  const time_t now = time(NULL);
  const struct tm *t = localtime(&now);
  char time_text[8];
  char date_text[24];
  char battery_text[24];
  char estimate_text[32];
  strftime(time_text, sizeof(time_text), clock_is_24h_style() ? "%H:%M" : "%I:%M", t);
  strftime(date_text, sizeof(date_text), "%A %e %b", t);
  const char *time_shown =
      (!clock_is_24h_style() && time_text[0] == '0') ? time_text + 1 : time_text;

  const char *status = !s_battery.is_plugged ? "On battery"
                       : s_battery.is_charging ? "Charging"
                                               : "Charged";
  snprintf(battery_text, sizeof(battery_text), "%s %d%%", status, s_battery.charge_percent);

  format_estimate(estimate_text, sizeof(estimate_text), now);

  const GColor accent = s_battery.is_plugged ? GColorGreen : GColorLightGray;

  graphics_context_set_text_color(ctx, GColorLightGray);
  draw_centered(ctx, date_text, FONT_KEY_GOTHIC_24_BOLD, GRect(0, mid - 92, w, 30));

  graphics_context_set_text_color(ctx, GColorWhite);
  draw_centered(ctx, time_shown, FONT_KEY_LECO_60_NUMBERS_AM_PM, GRect(0, mid - 56, w, 66));

  const GRect bar = GRect(BAR_MARGIN, mid + 30, w - 2 * BAR_MARGIN, BAR_HEIGHT);
  graphics_context_set_fill_color(ctx, GColorDarkGray);
  graphics_fill_rect(ctx, bar, BAR_HEIGHT / 2, GCornersAll);
  graphics_context_set_fill_color(ctx, accent);
  graphics_fill_rect(ctx,
                     GRect(bar.origin.x, bar.origin.y,
                           bar.size.w * s_battery.charge_percent / 100, BAR_HEIGHT),
                     BAR_HEIGHT / 2, GCornersAll);

  graphics_context_set_text_color(ctx, accent);
  draw_centered(ctx, battery_text, FONT_KEY_GOTHIC_24, GRect(0, mid + 42, w, 30));

  graphics_context_set_text_color(ctx, GColorWhite);
  draw_centered(ctx, estimate_text, FONT_KEY_GOTHIC_24_BOLD, GRect(0, mid + 68, w, 30));
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  layer_mark_dirty(s_canvas);
}

static void battery_handler(BatteryChargeState state) {
  APP_LOG(APP_LOG_LEVEL_INFO, "app: battery %d%% charging=%d plugged=%d",
          state.charge_percent, state.is_charging, state.is_plugged);
  const bool undocked = s_battery.is_plugged && !state.is_plugged;
  s_battery = state;
  layer_mark_dirty(s_canvas);
  if (undocked && s_auto_launched) {
    APP_LOG(APP_LOG_LEVEL_INFO, "app: undocked, closing");
    window_stack_pop_all(true);
  }
}

// The worker sends this after saving new charge timings.
static void worker_message_handler(uint16_t type, AppWorkerMessage *message) {
  load_model();
  layer_mark_dirty(s_canvas);
}

// Focus is lost while a system modal, such as "Charging", covers the app.
static void focus_handler(bool in_focus) {
  APP_LOG(APP_LOG_LEVEL_INFO, "app: in_focus=%d", in_focus);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
}

int main(void) {
  s_auto_launched = launch_reason() == APP_LAUNCH_WORKER;
  APP_LOG(APP_LOG_LEVEL_INFO, "app: launch_reason=%d auto=%d", launch_reason(), s_auto_launched);

  // Opening the app once by hand installs the worker that handles later docks.
  const AppWorkerResult worker = app_worker_launch();
  APP_LOG(APP_LOG_LEVEL_INFO, "app: app_worker_launch=%d", worker);

  s_battery = battery_state_service_peek();
  load_model();
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  app_focus_service_subscribe(focus_handler);
  app_worker_message_subscribe(worker_message_handler);

  app_event_loop();

  app_worker_message_unsubscribe();
  app_focus_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
}
