// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once
#include <stdbool.h>

// Power can disappear while a worker launch is still queued.
static inline bool dockview_should_close(bool worker_launch, bool plugged) {
  return worker_launch && !plugged;
}
