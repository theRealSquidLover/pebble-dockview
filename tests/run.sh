#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined \
  common/charge_model.c tests/charge_model_test.c -o build/charge_model_test
./build/charge_model_test
