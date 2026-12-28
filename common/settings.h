// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// How long the watch must be left alone on the charger before the clock opens
// again, in minutes, or 0 for never. The clock writes it and the worker reads it.
#define SETTING_RETURN_MINUTES_KEY 3
#define SETTING_RETURN_MINUTES_DEFAULT 2

#define settings_return_minutes() \
  (persist_exists(SETTING_RETURN_MINUTES_KEY) ? persist_read_int(SETTING_RETURN_MINUTES_KEY) \
                                              : SETTING_RETURN_MINUTES_DEFAULT)
