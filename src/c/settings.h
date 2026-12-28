#pragma once

#include <pebble.h>

#include "../../common/settings.h"
#include "time_font.h"

// The waits offered on the watch. src/js/pebble-js-app.js offers the same ones.
#define SETTINGS_RETURN_CHOICES { 1, 2, 5, 10, 30, 0 }

TimeFont settings_font(void);

// Both ignore values that aren't on offer.
void settings_set_font(int font);
void settings_set_return_minutes(int minutes);
