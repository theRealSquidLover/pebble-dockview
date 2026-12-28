// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <pebble.h>

// Settings arriving from the phone's settings page. A value is -1 if not sent.
typedef void (*PhoneSettingsHandler)(int font, int return_minutes, int light_mode);

void phone_confirm_reset(void);

// Listens for settings, and answers the phone when it asks for the current ones.
void phone_init(PhoneSettingsHandler handler);
