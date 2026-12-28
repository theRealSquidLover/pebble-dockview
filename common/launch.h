// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once
#include <stdbool.h>

// PebbleOS reports phone installs and later phone opens with the same reason.
static inline bool dockview_install_pending(bool phone_launch, bool seen, bool plugged) {
  return phone_launch && !seen && !plugged;
}

static inline bool dockview_setup_complete(bool pending, bool running, bool plugged) {
  return pending && running && !plugged;
}

// Power can disappear while a worker launch is still queued.
static inline bool dockview_should_close(bool worker_launch, bool plugged) {
  return worker_launch && !plugged;
}
