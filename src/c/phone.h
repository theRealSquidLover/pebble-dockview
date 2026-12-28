#pragma once

#include <pebble.h>

// Settings arriving from the phone's settings page. A value is -1 if not sent.
typedef void (*PhoneSettingsHandler)(int font, int return_minutes);

// Listens for settings, and answers the phone when it asks for the current ones.
void phone_init(PhoneSettingsHandler handler);

// Tells the phone the current settings, so that its page shows them.
void phone_send_settings(void);
