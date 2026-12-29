// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include <pebble.h>

#include "../../common/charge_model.h"
#include "../../common/messages.h"
#include "../../common/launch.h"
#include "orientation.h"
#include "phone.h"
#include "rotated.h"
#include "settings.h"
#include "time_font.h"

// Full-screen clock shown while the watch charges.

#define BAR_HEIGHT 10
#define BAR_MARGIN 20
#define LAUNCHED_KEY 6  // Separate from model and preferences (keys 1–5).

static Window *s_window;
static Layer *s_canvas;
static BatteryChargeState s_battery;
static bool s_auto_launched;
static bool s_worker_missing;
static bool s_install_pending;
static AppTimer *s_worker_check;
static AppTimer *s_saved_timer;
static time_t s_saved_until;
static ChargeModel s_model;
static Orientation s_orientation;
static TimeFont s_font;

static struct {
  GColor background, digits, secondary, track, charging;
} s_palette;

static void apply_palette(bool light) {
  s_palette.background = light ? GColorWhite : GColorBlack;
  s_palette.digits = light ? GColorBlack : GColorWhite;
  s_palette.secondary = light ? GColorDarkGray : GColorLightGray;
  s_palette.track = light ? GColorLightGray : GColorDarkGray;
  s_palette.charging = light ? GColorFromRGB(0, 85, 0) : GColorGreen;
  window_set_background_color(s_window, s_palette.background);
}

static struct {
  char time[8];
  char date[24];
  char battery[24];
  char estimate[32];
} s_text;

static void load_model(void) {
  charge_model_restore(&s_model,
                       persist_read_data(CHARGE_MODEL_PERSIST_KEY, &s_model, sizeof(s_model)));
}

static void draw_text(GContext *ctx, const char *text, GRect box) {
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD), box,
                     GTextOverflowModeTrailingEllipsis, GTextAlignmentCenter, NULL);
}

// Writes the time until full, or nothing when not charging.
static void format_estimate(char *text, size_t size, time_t now) {
  if (now < s_saved_until) {
    snprintf(text, size, "Settings saved");
    return;
  }
  if (s_worker_missing) {
    snprintf(text, size, "Auto-start off");
    return;
  }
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
    snprintf(text, size, "Learning...");
    return;
  }
  // Round to 5 minutes, or 10 from an hour up, to not promise more than we know.
  int minutes = estimate.seconds / 60;
  const int unit = minutes < 58 ? 5 : 10;
  if (minutes >= 5) {
    minutes = (minutes + (unit / 2)) / unit * unit;
  }
  const char *prefix = "About";
  if (minutes < 5) {
    snprintf(text, size, "Under 5 min left");
  } else if (minutes < 60) {
    snprintf(text, size, "%s %d min left", prefix, minutes);
  } else if (minutes % 60 == 0) {
    snprintf(text, size, "%s %d h left", prefix, minutes / 60);
  } else {
    snprintf(text, size, "%s %d h %d min left", prefix, minutes / 60, minutes % 60);
  }
}

static void update_text(void) {
  const time_t now = time(NULL);
  const struct tm *t = localtime(&now);
  strftime(s_text.time, sizeof(s_text.time), clock_is_24h_style() ? "%H:%M" : "%I:%M", t);
  if (!clock_is_24h_style() && s_text.time[0] == '0') {
    memmove(s_text.time, s_text.time + 1, strlen(s_text.time));
  }
  strftime(s_text.date, sizeof(s_text.date), "%A %e %b", t);
  const char *status = !s_battery.is_plugged ? "On battery"
                       : s_battery.is_charging ? "Charging"
                       : s_battery.charge_percent >= 100 ? "Charged"
                                                         : "Plugged in";
  snprintf(s_text.battery, sizeof(s_text.battery), "%s %d%%", status, s_battery.charge_percent);
  format_estimate(s_text.estimate, sizeof(s_text.estimate), now);
}

static void draw_bar(GContext *ctx, GRect bar, GColor accent) {
  graphics_context_set_fill_color(ctx, s_palette.track);
  graphics_fill_rect(ctx, bar, BAR_HEIGHT / 2, GCornersAll);
  bar.size.w = bar.size.w * s_battery.charge_percent / 100;
  graphics_context_set_fill_color(ctx, accent);
  graphics_fill_rect(ctx, bar, BAR_HEIGHT / 2, GCornersAll);
}

#ifdef PBL_ROUND

// The time goes across the middle, where the round screen is widest. The screen
// is as wide as it is high, so this layout does for every direction.
static void draw_layout(GContext *ctx, int16_t x, GSize size, GColor accent) {
  const int16_t w = size.w;
  const int16_t time_width = 228;
  const int16_t bar_margin = 45;

  graphics_context_set_text_color(ctx, s_palette.secondary);
  draw_text(ctx, s_text.date, GRect(x, 32, w, 30));
  graphics_context_set_fill_color(ctx, s_palette.digits);
  graphics_context_set_text_color(ctx, s_palette.digits);
  time_font_draw(ctx, s_text.time, GRect(x + (w - time_width) / 2, 70, time_width, 88), s_font);
  draw_bar(ctx, GRect(x + bar_margin, 169, w - 2 * bar_margin, BAR_HEIGHT), accent);
  graphics_context_set_text_color(ctx, accent);
  draw_text(ctx, s_text.battery, GRect(x, 179, w, 30));
  draw_text(ctx, s_text.estimate, GRect(x, 204, w, 30));
}

#else

static void draw_layout(GContext *ctx, int16_t x, GSize size, GColor accent) {
  const int16_t w = size.w;

  // Both layouts use the same digits, text font and order.
  const bool sideways = w > size.h;
  const int16_t time_height = sideways ? 104 : 96;
  const int16_t y = 12 + time_height;

  graphics_context_set_fill_color(ctx, s_palette.digits);
  graphics_context_set_text_color(ctx, s_palette.digits);
  time_font_draw(ctx, s_text.time, GRect(x, 12, w, time_height), s_font);
  graphics_context_set_text_color(ctx, s_palette.secondary);
  draw_text(ctx, s_text.date, GRect(x, y + 2, w, 30));
  draw_bar(ctx, GRect(x + BAR_MARGIN, y + 37, w - 2 * BAR_MARGIN, BAR_HEIGHT), accent);

  graphics_context_set_text_color(ctx, accent);
  const GRect line = GRect(x, y + 47, w, 30);
  if (!sideways) {
    draw_text(ctx, s_text.battery, line);
    draw_text(ctx, s_text.estimate, GRect(x, y + 75, w, 30));
  } else if (s_text.estimate[0]) {
    // One line has to do for both.
    char text[48];
    snprintf(text, sizeof(text), "%d%%  %s", s_battery.charge_percent, s_text.estimate);
    draw_text(ctx, text, line);
  } else {
    draw_text(ctx, s_text.battery, line);
  }
}

#endif

static void draw_scene(GContext *ctx, GSize size, int16_t offset_x) {
  const int16_t x = -offset_x;
  const GColor accent = s_battery.is_plugged ? s_palette.charging : s_palette.secondary;

  graphics_context_set_fill_color(ctx, s_palette.background);
  graphics_fill_rect(ctx, GRect(x, 0, size.w, size.h), 0, GCornerNone);

  draw_layout(ctx, x, size, accent);
}

static void canvas_update(Layer *layer, GContext *ctx) {
  const GSize screen = layer_get_bounds(layer).size;
  if (s_install_pending && !s_worker_missing) {
    graphics_context_set_text_color(ctx, s_palette.digits);
    draw_text(ctx, "Starting DockView", GRect(0, (screen.h - 30) / 2, screen.w, 30));
    return;
  }
  update_text();
  if (!rotated_draw(ctx, screen, s_orientation, draw_scene)) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "app: could not turn the clock");
    draw_scene(ctx, screen, 0);
  }
}

static void orientation_handler(Orientation orientation) {
  s_orientation = orientation;
  if (s_canvas) layer_mark_dirty(s_canvas);
}

static void check_worker(void *context) {
  s_worker_check = NULL;
  s_worker_missing = !app_worker_is_running();
  if (dockview_setup_complete(s_install_pending, !s_worker_missing,
                              battery_state_service_peek().is_plugged)) {
    s_install_pending = false;
    APP_LOG(APP_LOG_LEVEL_INFO, "app: worker ready after install, closing");
    window_stack_pop_all(false);
    return;
  }
  if (s_canvas) layer_mark_dirty(s_canvas);
}

static void tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  if (!s_worker_check) {
    check_worker(NULL);
  } else if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}

static void battery_handler(BatteryChargeState state) {
  APP_LOG(APP_LOG_LEVEL_INFO, "app: battery %d%% charging=%d plugged=%d",
          state.charge_percent, state.is_charging, state.is_plugged);
  // Once docked, never let a delayed setup check dismiss the clock.
  if (state.is_plugged) s_install_pending = false;
  s_battery = state;
  if (s_canvas) layer_mark_dirty(s_canvas);
  if (dockview_should_close(s_auto_launched, state.is_plugged)) {
    APP_LOG(APP_LOG_LEVEL_INFO, "app: undocked, closing");
    window_stack_pop_all(true);
  }
}

static void worker_message_handler(uint16_t type, AppWorkerMessage *message) {
  if (type == MessageHistoryReset) {
    load_model();
    if (s_canvas) layer_mark_dirty(s_canvas);
    phone_confirm_reset();
  } else if (type == MessageModelChanged) {
    load_model();
    if (s_canvas) layer_mark_dirty(s_canvas);
  } else if (type == MessageAreYouOpen) {
    AppWorkerMessage reply = { 0 };
    app_worker_send_message(MessageOpen, &reply);
  }
}

// Focus is lost while a system modal, such as "Charging", covers the app.
static void focus_handler(bool in_focus) {
  APP_LOG(APP_LOG_LEVEL_INFO, "app: in_focus=%d", in_focus);
  if (in_focus && !s_worker_check) {
    check_worker(NULL);
  }
}

static void refresh_after_save(void *context) {
  s_saved_timer = NULL;
  s_saved_until = 0;
  if (s_canvas) layer_mark_dirty(s_canvas);
}

static void phone_settings_handler(int font, int return_minutes, int light_mode) {
  settings_set_font(font);
  settings_set_return_minutes(return_minutes);
  settings_set_light_mode(light_mode);
  const bool light = settings_light_mode();
  apply_palette(light);
  if ((font >= 0 || return_minutes >= 0 || light_mode >= 0) &&
      (light_mode < 0 || light_mode == light) &&
      (font < 0 || font == (int)settings_font()) &&
      (return_minutes < 0 || return_minutes == settings_return_minutes())) {
    s_saved_until = time(NULL) + 3;
    if (s_saved_timer) app_timer_cancel(s_saved_timer);
    s_saved_timer = app_timer_register(3000, refresh_after_save, NULL);
  }
  s_font = settings_font();
  if (s_canvas) layer_mark_dirty(s_canvas);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_canvas = layer_create(layer_get_bounds(root));
  layer_set_update_proc(s_canvas, canvas_update);
  layer_add_child(root, s_canvas);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
  s_canvas = NULL;
}

int main(void) {
  s_auto_launched = launch_reason() == APP_LAUNCH_WORKER;
  APP_LOG(APP_LOG_LEVEL_INFO, "app: launch_reason=%d auto=%d", launch_reason(), s_auto_launched);

  if (dockview_should_close(s_auto_launched, battery_state_service_peek().is_plugged)) {
    return 0;
  }
  const bool seen = persist_exists(LAUNCHED_KEY);
  s_install_pending = dockview_install_pending(launch_reason() == APP_LAUNCH_PHONE,
                                               seen, battery_state_service_peek().is_plugged);
  if (!seen && persist_write_int(LAUNCHED_KEY, 1) < 0) {
    // Without a durable marker, keep the app open rather than close on every phone launch.
    s_install_pending = false;
  }
  const AppWorkerResult worker = app_worker_launch();
  APP_LOG(APP_LOG_LEVEL_INFO, "app: app_worker_launch=%d", worker);

  s_battery = battery_state_service_peek();
  if (dockview_setup_complete(s_install_pending, app_worker_is_running(), s_battery.is_plugged)) {
    return 0;
  }
  load_model();
  s_font = settings_font();
  s_window = window_create();
  apply_palette(settings_light_mode());
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  s_orientation = orientation_subscribe(orientation_handler);
  // Not animated: rotated_draw() needs the window at its final position.
  window_stack_push(s_window, false);

  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
  battery_state_service_subscribe(battery_handler);
  // Close the gap between the initial peek and the subscription.
  battery_handler(battery_state_service_peek());
  // Launch success means queued. Verify after the system prompt, too.
  s_worker_check = app_timer_register(s_install_pending ? 500 : 3000, check_worker, NULL);
  app_focus_service_subscribe(focus_handler);
  app_worker_message_subscribe(worker_message_handler);
  phone_init(phone_settings_handler);

  app_event_loop();

  AppWorkerMessage closing = { 0 };
  app_worker_send_message(MessageClosing, &closing);

  if (s_worker_check) {
    app_timer_cancel(s_worker_check);
  }
  if (s_saved_timer) {
    app_timer_cancel(s_saved_timer);
  }
  orientation_unsubscribe();
  app_worker_message_unsubscribe();
  app_focus_service_unsubscribe();
  battery_state_service_unsubscribe();
  tick_timer_service_unsubscribe();
  window_destroy(s_window);
  time_font_unload();
}
