// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

// Messages between the clock and its worker.
enum {
  MessageModelChanged = 0,  // Worker to clock: new charge timings are stored.
  MessageAreYouOpen,        // Worker to clock.
  MessageOpen,              // Clock to worker, in reply.
  MessageClosing,           // Clock to worker.
  MessageHistoryReset,      // Worker confirms the reset was persisted.
  MessageResetHistory,      // Clock to worker, after explicit confirmation.
  MessageSettingsChanged,   // Clock to worker.
};
