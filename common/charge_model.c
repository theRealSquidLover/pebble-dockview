#include "charge_model.h"

#include <string.h>

// The level jumps when power is connected, because the battery's voltage does.
// Rises are not timed until it has had this many seconds to settle.
#define SETTLE_SECONDS (5 * 60)
// Single rises are uneven, so each speed is averaged over at least this long.
#define MIN_TIMED_SECONDS (5 * 60)

// Speeds outside this range, in tenths of a second per percent, come from clock
// changes, not from charging.
#define MIN_SPEED (20 * 10)
#define MAX_SPEED (3600 * 10)

void charge_model_init(ChargeModel *model) {
  memset(model, 0, sizeof(*model));
  model->version = CHARGE_MODEL_VERSION;
}

static void prv_learn(ChargeModel *model, uint8_t from, uint8_t to, uint32_t seconds) {
  if (seconds > (uint32_t)(to - from) * (MAX_SPEED / 10)) {
    return;
  }
  const uint32_t sample = seconds * 10 / (to - from);
  if (sample < MIN_SPEED) {
    return;
  }
  // Once per percent, so a 10% rise counts for as much as ten 1% rises.
  for (uint8_t p = from; p < to; p++) {
    uint16_t *speed = &model->speed[p / 10];
    *speed = *speed ? (3 * (uint32_t)*speed + sample + 2) / 4 : sample;
  }
}

// Ends the stretch being timed if it is long enough to learn from.
static void prv_finish_stretch(ChargeModel *model, uint8_t percent, uint32_t now) {
  if (!model->timed_since) {
    return;
  }
  if (now < model->timed_since) {  // The clock was set back.
    model->timed_since = 0;
  } else if (now - model->timed_since >= MIN_TIMED_SECONDS) {
    prv_learn(model, model->timed_from, percent, now - model->timed_since);
    model->timed_since = 0;
  }
}

bool charge_model_update(ChargeModel *model, uint8_t percent, bool charging, uint32_t now) {
  if (percent > 100) {
    percent = 100;
  }
  if (!charging) {
    const bool changed = model->charging;
    // Reaching full can end charging in the same reading as the last rise.
    if (changed && percent == 100 && model->percent < 100) {
      prv_finish_stretch(model, percent, now);
    }
    model->charging = false;
    model->step = 0;
    model->timed_since = 0;
    return changed;
  }
  if (!model->charging) {
    model->charging = true;
    model->percent = percent;
    model->start_time = now;
    model->step = 0;
    model->timed_since = 0;
    return true;
  }
  if (percent == model->percent) {
    return false;
  }
  if (percent < model->percent) {
    model->percent = percent;
    model->step = 0;
    model->timed_since = 0;
    return true;
  }
  prv_finish_stretch(model, percent, now);
  model->step = percent - model->percent;
  model->percent = percent;
  model->rise_time = now;
  if (now < model->start_time) {
    model->start_time = now;
  }
  // Stretches start at a rise, because only then is the exact level known.
  if (!model->timed_since && now - model->start_time >= SETTLE_SECONDS) {
    model->timed_from = percent;
    model->timed_since = now;
  }
  return true;
}

// Speed for a bucket, or for the nearest measured one, preferring those below.
static uint16_t prv_speed(const ChargeModel *model, int bucket, bool *measured) {
  *measured = model->speed[bucket] != 0;
  for (int b = bucket; b >= 0; b--) {
    if (model->speed[b]) {
      return model->speed[b];
    }
  }
  for (int b = bucket + 1; b < CHARGE_MODEL_BUCKETS; b++) {
    if (model->speed[b]) {
      return model->speed[b];
    }
  }
  return 0;
}

ChargeEstimate charge_model_estimate(const ChargeModel *model, uint8_t percent, uint32_t now) {
  ChargeEstimate estimate = { .known = true };
  uint32_t tenths = 0;
  for (int p = percent; p < 100; p++) {
    bool measured;
    const uint16_t speed = prv_speed(model, p / 10, &measured);
    if (!speed) {
      return (ChargeEstimate) { .known = false };
    }
    if (!measured) {
      estimate.lower_bound = true;
    }
    tenths += speed;
  }
  // Count down between rises, but never past the next expected one.
  if (percent < 100 && model->charging && model->step && model->percent == percent &&
      now > model->rise_time) {
    bool measured;
    uint32_t limit = (uint32_t)prv_speed(model, percent / 10, &measured) * model->step;
    if (limit > tenths) {
      limit = tenths;
    }
    const uint32_t elapsed = now - model->rise_time;
    tenths -= elapsed < limit / 10 ? elapsed * 10 : limit;
  }
  estimate.seconds = tenths / 10;
  return estimate;
}
