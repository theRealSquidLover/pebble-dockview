// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#include "charge_model.h"

#include <stddef.h>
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

// How many stretches in a row must disagree with the learned speed, and agree
// with each other, before they replace it.
#define OUTLIERS_TO_RELEARN 3

bool charge_clock_check(uint32_t *last, uint32_t now) {
  // A missed heartbeat is also a reason to discard the current interval.
  const bool valid = !*last || (now >= *last && now - *last <= 90);
  *last = now;
  return valid;
}

void charge_model_init(ChargeModel *model) {
  memset(model, 0, sizeof(*model));
  model->version = CHARGE_MODEL_VERSION;
}

void charge_model_restore(ChargeModel *model, int bytes_read) {
  const int v2_size = offsetof(ChargeModel, outlier);
  if (bytes_read == v2_size && model->version == 2) {
    memset((uint8_t *)model + v2_size, 0, sizeof(*model) - v2_size);
    model->version = CHARGE_MODEL_VERSION;
  } else if (bytes_read != (int)sizeof(*model) || model->version != CHARGE_MODEL_VERSION) {
    charge_model_init(model);
  }
}

static bool prv_differs(uint32_t a, uint32_t b, uint32_t factor) {
  return a > factor * b || a * factor < b;
}

// Returns true if the sample may be averaged into the bucket's speed.
static bool prv_accept(ChargeModel *model, int bucket, uint32_t sample) {
  uint16_t *speed = &model->speed[bucket];
  uint16_t *outlier = &model->outlier[bucket];
  uint8_t *count = &model->outlier_count[bucket];
  // A single anomalous reading must not dominate established history.
  if (!*speed || !prv_differs(sample, *speed, 4)) {
    *count = 0;
    return true;
  }
  // But the history itself can be the anomaly, or the charger can change.
  if (*count && !prv_differs(sample, *outlier, 2)) {
    *outlier = (*outlier + sample) / 2;
    (*count)++;
  } else {
    *outlier = sample;
    *count = 1;
  }
  if (*count >= OUTLIERS_TO_RELEARN) {
    *speed = *outlier;
    *count = 0;
  }
  return false;
}

static void prv_learn(ChargeModel *model, uint8_t from, uint8_t to, uint32_t seconds) {
  if (seconds > (uint32_t)(to - from) * (MAX_SPEED / 10)) {
    return;
  }
  const uint32_t sample = seconds * 10 / (to - from);
  if (sample < MIN_SPEED) {
    return;
  }
  bool accepted = false;
  for (uint8_t p = from; p < to; p++) {
    // Outliers count once per stretch, however many percent it covers.
    if (p == from || p % 10 == 0) {
      accepted = prv_accept(model, p / 10, sample);
    }
    // Once per percent, so a 10% rise counts for as much as ten 1% rises.
    if (accepted) {
      uint16_t *speed = &model->speed[p / 10];
      *speed = *speed ? (3 * (uint32_t)*speed + sample + 2) / 4 : sample;
    }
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

ChargeEstimate charge_model_estimate(const ChargeModel *model, uint8_t percent, uint32_t now) {
  ChargeEstimate estimate = { .known = true };
  uint32_t tenths = 0;
  for (int p = percent; p < 100; p++) {
    const uint16_t speed = model->speed[p / 10];
    if (!speed) {
      // A top-up near full tells us nothing about the fast part of a charge.
      return (ChargeEstimate) { .known = false };
    }
    tenths += speed;
  }
  // Count down between rises, but never past the next expected one.
  if (percent < 100 && model->charging && model->step && model->percent == percent &&
      now > model->rise_time) {
    uint32_t limit = (uint32_t)model->speed[percent / 10] * model->step;
    if (limit > tenths) {
      limit = tenths;
    }
    const uint32_t elapsed = now - model->rise_time;
    tenths -= elapsed < limit / 10 ? elapsed * 10 : limit;
  }
  estimate.seconds = tenths / 10;
  return estimate;
}
