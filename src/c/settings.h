#pragma once

#include <pebble.h>

#include "../../common/settings.h"
#include "time_font.h"

TimeFont settings_font(void);

// Both ignore values that src/js/pebble-js-app.js doesn't offer.
void settings_set_font(int font);
void settings_set_return_minutes(int minutes);
