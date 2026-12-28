// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <pebble_worker.h>

// Opens the clock again if it was closed on the charger and the watch has been
// left alone for as long as the setting says.
//
// Workers can't see button presses, touches or which app is open. What they can
// see is the watch moving, so any movement counts as someone using it.

void idle_return_set_docked(bool docked);
void idle_return_handle_message(uint16_t type);
