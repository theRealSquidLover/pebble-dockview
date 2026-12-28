// SPDX-FileCopyrightText: 2026 theRealSquidLover
// SPDX-License-Identifier: GPL-3.0-only

#pragma once

#include <stdbool.h>
#include <stdint.h>

// Estimates the time until full from how fast the charge level has risen.
//
// PebbleOS reports only a percentage, so the worker times each rise and keeps
// the charging speed for every tenth of the battery. Batteries slow down as
// they fill, and separate speeds let past charges account for that. The worker
// writes the model to persistent storage and the clock reads it.

#define CHARGE_MODEL_PERSIST_KEY 1
// Version 1 learned from the jump in level just after plug-in, so its speeds are
// discarded. Version 2 lacked the outlier fields, and its speeds are kept.
#define CHARGE_MODEL_VERSION 3
#define CHARGE_MODEL_BUCKETS 10

typedef struct {
  uint8_t version;
  uint8_t percent;    // Level at the last update while charging.
  uint8_t step;       // Size of the last rise, or 0 if none yet this charge.
  bool charging;
  uint8_t timed_from; // Level when the stretch being timed began.
  uint32_t start_time; // When this charge began.
  uint32_t rise_time; // When the last rise happened; valid if step > 0.
  uint32_t timed_since; // When the stretch being timed began, or 0 if none is.
  // Tenths of a second per percent for 0-9%, 10-19%, ...; 0 if not measured.
  uint16_t speed[CHARGE_MODEL_BUCKETS];
  // Version 2 ended here.
  // Average of the recent stretches that disagree with `speed`, and their number.
  uint16_t outlier[CHARGE_MODEL_BUCKETS];
  uint8_t outlier_count[CHARGE_MODEL_BUCKETS];
} ChargeModel;

typedef struct {
  bool known;        // Every remaining bucket has a measurement.
  uint32_t seconds;
} ChargeEstimate;

// Call on battery changes and at least once per minute while charging.
bool charge_clock_check(uint32_t *last, uint32_t now);

void charge_model_init(ChargeModel *model);

// Checks a model just read from storage, given the result of the read. Upgrades
// version 2, and starts afresh if there is nothing usable.
void charge_model_restore(ChargeModel *model, int bytes_read);

// Feeds in a battery reading. Returns true if the model changed.
bool charge_model_update(ChargeModel *model, uint8_t percent, bool charging, uint32_t now);

ChargeEstimate charge_model_estimate(const ChargeModel *model, uint8_t percent, uint32_t now);
