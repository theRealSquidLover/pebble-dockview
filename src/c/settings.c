#include "settings.h"

#include "../../common/messages.h"

#define FONT_KEY 4  // Keys 1 to 3 are used elsewhere; see common/ and orientation.c.

TimeFont settings_font(void) {
  const int font = persist_read_int(FONT_KEY);  // 0, the block font, if never set.
  return font >= 0 && font < TimeFontCount ? font : TimeFontBlock;
}

void settings_set_font(int font) {
  if (font >= 0 && font < TimeFontCount) {
    persist_write_int(FONT_KEY, font);
  }
}

void settings_set_return_minutes(int minutes) {
  static const uint8_t CHOICES[] = SETTINGS_RETURN_CHOICES;
  for (size_t i = 0; i < ARRAY_LENGTH(CHOICES); i++) {
    if (CHOICES[i] == minutes) {
      persist_write_int(SETTING_RETURN_MINUTES_KEY, minutes);
      AppWorkerMessage message = { 0 };
      app_worker_send_message(MessageSettingsChanged, &message);
      return;
    }
  }
}
