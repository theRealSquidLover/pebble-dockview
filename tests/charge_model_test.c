// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

// Runs on the computer: ./tests/run.sh
#include "../common/charge_model.h"
#include "../common/launch.h"

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(cond) do { if (!(cond)) { \
  printf("%s:%d: failed: %s\n", __FILE__, __LINE__, #cond); exit(1); } } while (0)

// True charging curve: 60 s per percent to 80%, slowing to 240 s near full.
static uint32_t curve(int p) { return p < 80 ? 60 : p < 90 ? 120 : 240; }

static uint32_t true_remaining(int p) {
  uint32_t s = 0;
  for (; p < 100; p++) s += curve(p);
  return s;
}

// Charges from `from` to full, reporting in multiples of `step`. Returns the
// worst error in seconds, among estimates that claim to be complete.
static uint32_t charge(ChargeModel *m, int from, int step, uint32_t *now) {
  uint32_t worst = 0;
  charge_model_update(m, from / step * step, true, *now);
  for (int p = from; p < 100; p++) {
    *now += curve(p);
    const int shown = (p + 1) / step * step;
    charge_model_update(m, shown, p + 1 < 100, *now);
    const ChargeEstimate e = charge_model_estimate(m, shown, *now);
    if (e.known) {
      const uint32_t want = true_remaining(p + 1);
      const uint32_t err = e.seconds > want ? e.seconds - want : want - e.seconds;
      if (err > worst) worst = err;
    }
  }
  *now += 36000;
  charge_model_update(m, 100, false, *now);
  return worst;
}

int main(void) {
  // Only an unplugged first phone launch can enter setup. A manual first open
  // and a later phone open must both remain usable for changing settings.
  CHECK(dockview_install_pending(true, false, false));
  CHECK(!dockview_install_pending(false, false, false));
  CHECK(!dockview_install_pending(true, true, false));
  CHECK(!dockview_install_pending(true, false, true));
  CHECK(!dockview_setup_complete(true, false, false));
  CHECK(!dockview_setup_complete(true, true, true));
  CHECK(!dockview_setup_complete(false, true, false));
  CHECK(dockview_setup_complete(true, true, false));

  CHECK(dockview_should_close(true, false));
  CHECK(!dockview_should_close(true, true));
  CHECK(!dockview_should_close(false, false));
  CHECK(!dockview_should_close(false, true));
  uint32_t now = 1000000;
  ChargeModel m;

  // The jump after plug-in is not learned from, nor are the first rises.
  charge_model_init(&m);
  CHECK(!charge_model_estimate(&m, 78, now).known);
  charge_model_update(&m, 78, true, now);
  for (int p = 79; p <= 81; p++) charge_model_update(&m, p, true, now += 25);
  CHECK(!charge_model_estimate(&m, 81, now).known);

  // Then speeds are averaged over at least five minutes, even if rises are uneven.
  charge_model_init(&m);
  charge_model_update(&m, 40, true, now);
  charge_model_update(&m, 41, true, now += 300);
  for (int p = 42; p <= 46; p++) {
    CHECK(!charge_model_estimate(&m, p - 1, now).known);
    charge_model_update(&m, p, true, now += p % 2 ? 90 : 40);
  }
  ChargeEstimate e = charge_model_estimate(&m, 46, now);
  CHECK(!e.known && m.speed[4] == 600);
  for (int b = 5; b < 10; b++) m.speed[b] = 600;
  CHECK(charge_model_estimate(&m, 46, now).seconds == 54 * 60);
  // It counts down between rises, and stops at the next expected one.
  CHECK(charge_model_estimate(&m, 46, now + 30).seconds == 54 * 60 - 30);
  CHECK(charge_model_estimate(&m, 46, now + 5000).seconds == 53 * 60);
  // A repeated reading changes nothing; a drop restarts the timing.
  CHECK(!charge_model_update(&m, 46, true, now + 5));
  CHECK(charge_model_update(&m, 45, true, now + 5) && m.step == 0 && m.timed_since == 0);

  // A slow top-up alone cannot predict a charge starting at 20%.
  charge_model_init(&m);
  charge(&m, 90, 1, &now);
  CHECK(m.speed[9] && !charge_model_estimate(&m, 20, now).known);
  CHECK(charge_model_estimate(&m, 95, now).known);

  uint32_t last = 0;
  CHECK(charge_clock_check(&last, 1000));
  CHECK(charge_clock_check(&last, 1060));
  CHECK(!charge_clock_check(&last, 4720));
  CHECK(!charge_clock_check(&last, 1180));
  CHECK(charge_clock_check(&last, 1240));
  charge_model_init(&m);
  m.speed[4] = 600;
  charge_model_update(&m, 40, true, 1000);
  charge_model_update(&m, 45, true, 1300);
  charge_model_update(&m, 47, true, 5020);
  CHECK(m.speed[4] == 600);

  // After one full charge, the next one is estimated well, slow-down included.
  for (int step = 1; step <= 10; step += 9) {
    charge_model_init(&m);
    charge(&m, 0, step, &now);
    CHECK(charge_model_estimate(&m, 23, now).known);
    const uint32_t worst = charge(&m, 23, step, &now);
    printf("%d%% steps: worst error on second charge %u s of %u s\n", step,
           (unsigned)worst, (unsigned)true_remaining(23));
    // Stretches that cross into a slower tenth blur the two by up to 5 minutes,
    // and the level can be up to one step above the first reading.
    CHECK(worst <= (step == 1 ? 300 : 600));
  }

  // Clock jumps, forwards or backwards, don't disturb what was learned.
  const ChargeModel before = m;
  charge_model_update(&m, 50, true, now);
  charge_model_update(&m, 60, true, now += 600);
  charge_model_update(&m, 70, true, now + 100000);
  charge_model_update(&m, 80, true, now - 100000);
  charge_model_update(&m, 90, true, now - 100000 + 5);
  for (int b = 0; b < CHARGE_MODEL_BUCKETS; b++) CHECK(m.speed[b] == before.speed[b]);

  // One odd stretch is ignored, but a wrong first measurement is not kept forever.
  charge_model_init(&m);
  m.speed[4] = 600;
  for (int i = 1; i <= 3; i++) {
    charge_model_update(&m, 40, false, now);
    charge_model_update(&m, 40, true, now);
    charge_model_update(&m, 41, true, now += 300);
    charge_model_update(&m, 43, true, now += 600);
    CHECK(m.speed[4] == (i < 3 ? 600 : 3000));
  }
  // Outliers must be consecutive and agree with each other.
  m.speed[4] = 600;
  const uint32_t odd[] = { 600, 600, 120, 600, 600, 6000, 600, 600 };
  for (size_t i = 0; i < sizeof(odd) / sizeof(odd[0]); i++) {
    charge_model_update(&m, 40, false, now);
    charge_model_update(&m, 40, true, now);
    charge_model_update(&m, 41, true, now += 300);
    charge_model_update(&m, odd[i] == 120 ? 46 : 43, true, now += odd[i] == 120 ? 300 : odd[i]);
    CHECK(m.speed[4] == 600);
  }

  // Speeds learned by version 2 survive the update; anything else starts afresh.
  const int v2_size = offsetof(ChargeModel, outlier);
  CHECK(v2_size == 40);
  memset(&m, 0xff, sizeof(m));
  m.version = 2;
  m.speed[4] = 600;
  charge_model_restore(&m, v2_size);
  CHECK(m.version == CHARGE_MODEL_VERSION && m.speed[4] == 600);
  CHECK(m.outlier[4] == 0 && m.outlier_count[9] == 0);
  charge_model_restore(&m, sizeof(m));
  CHECK(m.speed[4] == 600);
  charge_model_restore(&m, -4);
  CHECK(m.version == CHARGE_MODEL_VERSION && m.speed[4] == 0);

  CHECK(charge_model_estimate(&m, 100, now).seconds == 0);
  puts("ok");
  return 0;
}
