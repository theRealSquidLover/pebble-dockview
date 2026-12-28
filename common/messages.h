#pragma once

// Messages between the clock and its worker.
enum {
  MessageModelChanged = 0,  // Worker to clock: new charge timings are stored.
  MessageAreYouOpen,        // Worker to clock.
  MessageOpen,              // Clock to worker, in reply.
  MessageClosing,           // Clock to worker.
  MessageSettingsChanged,   // Clock to worker.
};
