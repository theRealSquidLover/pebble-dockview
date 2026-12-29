#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 theRealSquidLover
# SPDX-License-Identifier: GPL-3.0-only

set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  common/charge_model.c tests/charge_model_test.c -o build/charge_model_test
./build/charge_model_test

cat tests/settings_test.js src/js/pebble-js-app.js > build/test-settings.js
echo 'var res = testSettings(); if (typeof console !== "undefined") console.log(res); else res;' >> build/test-settings.js
if command -v osascript >/dev/null; then
  osascript -l JavaScript build/test-settings.js
elif command -v node >/dev/null; then
  node build/test-settings.js
elif [ -n "${CI:-}" ]; then
  echo "Missing JavaScript runtime for phone tests in CI" >&2
  exit 1
else
  echo "Skipped phone tests: no local JavaScript runtime" >&2
fi
