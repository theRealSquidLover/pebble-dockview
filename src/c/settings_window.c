#include "settings_window.h"

#include "phone.h"
#include "settings.h"

// Round screens cut off the ends of rows, so everything stays near the middle.
#define HEADER_MARGIN PBL_IF_ROUND_ELSE(40, 8)
#define TEXT_ALIGNMENT PBL_IF_ROUND_ELSE(GTextAlignmentCenter, GTextAlignmentLeft)

static const uint8_t MINUTES[] = SETTINGS_RETURN_CHOICES;

static Window *s_window;
static MenuLayer *s_menu;

static uint16_t prv_num_rows(MenuLayer *menu, uint16_t section, void *context) {
  return ARRAY_LENGTH(MINUTES);
}

static int16_t prv_header_height(MenuLayer *menu, uint16_t section, void *context) {
  return 48;
}

static int16_t prv_row_height(MenuLayer *menu, MenuIndex *index, void *context) {
  return 36;
}

static void prv_draw_header(GContext *ctx, const Layer *cell, uint16_t section, void *context) {
  const GRect bounds = layer_get_bounds(cell);
  graphics_context_set_text_color(ctx, GColorLightGray);
  graphics_draw_text(ctx, "While charging, reopen the clock after",
                     fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
                     GRect(HEADER_MARGIN, 0, bounds.size.w - 2 * HEADER_MARGIN, bounds.size.h),
                     GTextOverflowModeWordWrap, TEXT_ALIGNMENT, NULL);
}

static void prv_draw_row(GContext *ctx, const Layer *cell, MenuIndex *index, void *context) {
  const GRect bounds = layer_get_bounds(cell);
  const int minutes = MINUTES[index->row];
  char text[16];
  if (minutes) {
    snprintf(text, sizeof(text), "%d min", minutes);
  } else {
    snprintf(text, sizeof(text), "Never");
  }
  graphics_draw_text(ctx, text, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD),
                     PBL_IF_ROUND_ELSE(GRect(0, 1, bounds.size.w, 30),
                                       GRect(8, 1, bounds.size.w - 48, 30)),
                     GTextOverflowModeTrailingEllipsis, TEXT_ALIGNMENT, NULL);
  const GPoint mark = GPoint(PBL_IF_ROUND_ELSE(bounds.size.w / 2 + 52, bounds.size.w - 20),
                             bounds.size.h / 2);
  graphics_context_set_stroke_width(ctx, 2);
  graphics_context_set_stroke_color(ctx, menu_cell_layer_is_highlighted(cell) ? GColorBlack
                                                                               : GColorWhite);
  graphics_draw_circle(ctx, mark, 7);
  if (minutes == settings_return_minutes()) {
    graphics_context_set_fill_color(ctx, menu_cell_layer_is_highlighted(cell) ? GColorBlack
                                                                               : GColorWhite);
    graphics_fill_circle(ctx, mark, 4);
  }
}

static void prv_select(MenuLayer *menu, MenuIndex *index, void *context) {
  settings_set_return_minutes(MINUTES[index->row]);
  phone_send_settings();
  // Not animated: see main() in dockview.c.
  window_stack_pop(false);
}

static void prv_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  s_menu = menu_layer_create(layer_get_bounds(root));
  menu_layer_set_callbacks(s_menu, NULL, (MenuLayerCallbacks) {
    .get_num_rows = prv_num_rows,
    .get_header_height = prv_header_height,
    .get_cell_height = prv_row_height,
    .draw_header = prv_draw_header,
    .draw_row = prv_draw_row,
    .select_click = prv_select,
  });
  menu_layer_set_normal_colors(s_menu, GColorBlack, GColorWhite);
  menu_layer_set_highlight_colors(s_menu, GColorGreen, GColorBlack);
  menu_layer_set_click_config_onto_window(s_menu, window);
  layer_add_child(root, menu_layer_get_layer(s_menu));

  for (uint16_t row = 0; row < ARRAY_LENGTH(MINUTES); row++) {
    if (MINUTES[row] == settings_return_minutes()) {
      menu_layer_set_selected_index(s_menu, MenuIndex(0, row), MenuRowAlignCenter, false);
    }
  }
}

static void prv_unload(Window *window) {
  menu_layer_destroy(s_menu);
  window_destroy(s_window);
  s_window = NULL;
}

void settings_window_push(void) {
  if (s_window) {
    return;
  }
  s_window = window_create();
  window_set_background_color(s_window, GColorBlack);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_load,
    .unload = prv_unload,
  });
  window_stack_push(s_window, false);
}
