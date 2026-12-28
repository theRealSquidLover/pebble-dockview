// Runs on the computer: ./tests/run.sh
#include "../common/charge_model.h"

#include <stdio.h>
#include <stdlib.h>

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
    if (e.known && !e.lower_bound) {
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
  uint32_t now = 1000000;
  ChargeModel m;

  // Nothing is known until two rises have been seen.
  charge_model_init(&m);
  CHECK(!charge_model_estimate(&m, 40, now).known);
  charge_model_update(&m, 40, true, now);
  charge_model_update(&m, 41, true, now += 7);
  CHECK(!charge_model_estimate(&m, 41, now).known);
  charge_model_update(&m, 42, true, now += 60);
  ChargeEstimate e = charge_model_estimate(&m, 42, now);
  CHECK(e.known && e.lower_bound && e.seconds == 58 * 60);
  // It counts down between rises, and stops at the next expected one.
  CHECK(charge_model_estimate(&m, 42, now + 30).seconds == 58 * 60 - 30);
  CHECK(charge_model_estimate(&m, 42, now + 5000).seconds == 57 * 60);
  // A repeated reading changes nothing; a drop restarts the timing.
  CHECK(!charge_model_update(&m, 42, true, now + 5));
  CHECK(charge_model_update(&m, 41, true, now + 5) && m.step == 0);

  // After one full charge, the next one is estimated well, slow-down included.
  for (int step = 1; step <= 10; step += 9) {
    charge_model_init(&m);
    charge(&m, 0, step, &now);
    const uint32_t worst = charge(&m, 23, step, &now);
    printf("%d%% steps: worst error on second charge %u s of %u s\n", step,
           (unsigned)worst, (unsigned)true_remaining(23));
    // The level can be up to one step above the reading when charging starts.
    CHECK(worst <= (uint32_t)step * 60);
  }

  // Clock jumps, forwards or backwards, don't disturb what was learned.
  const ChargeModel before = m;
  charge_model_update(&m, 50, true, now);
  charge_model_update(&m, 60, true, now += 600);
  charge_model_update(&m, 70, true, now + 100000);
  charge_model_update(&m, 80, true, now - 100000);
  charge_model_update(&m, 90, true, now - 100000 + 5);
  for (int b = 0; b < CHARGE_MODEL_BUCKETS; b++) CHECK(m.speed[b] == before.speed[b]);

  CHECK(charge_model_estimate(&m, 100, now).seconds == 0);
  puts("ok");
  return 0;
}
