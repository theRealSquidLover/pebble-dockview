#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 theRealSquidLover
# SPDX-License-Identifier: GPL-3.0-only

# Installs the pinned Pebble toolchain on x86-64 Linux: pebble-tool 5.5.0 into
# .venv and SDK 4.44 into ~/.local/share/pebble-sdk. Needs uv and Python 3.13.18.
#
# This replaces `pebble sdk install`, which does not check the downloads'
# hashes on its fallback server and runs `npm install` on version ranges. The
# npm packages only combine several phone-side JavaScript files into one, and
# this app has a single file.
set -euo pipefail

export UV_PYTHON_DOWNLOADS=never
[[ "$(uv --version)" =~ ^uv[[:space:]]0\.13\.17([[:space:]]|$) ]] || { echo "Requires uv 0.13.17" >&2; exit 1; }
python_bin=$(command -v python3.13)
[[ "$("$python_bin" --version)" == "Python 3.13.18" ]] || { echo "Requires Python 3.13.18" >&2; exit 1; }

SDK_VERSION=4.44
CORE_SHA256=f9ce98a335edb3a2b172a4432978bb03f7d434818ac87941486cb8e3b8003fd7
TOOLCHAIN_SHA256=052a9e8018dd2e8dc0b0c0fc5dc5f41a23f215af2d9e2739200a82e9cd94e3a4

root=$(cd "$(dirname "$0")/.." && pwd)
persist="${XDG_DATA_HOME:-$HOME/.local/share}/pebble-sdk"
sdk="$persist/SDKs/$SDK_VERSION"
url="https://sdk.repebble.com/releases/$SDK_VERSION"

if [ -e "$HOME/.pebble-sdk" ]; then
  echo "~/.pebble-sdk exists and pebble-tool would use it instead; move it away first." >&2
  exit 1
fi
if [ -e "$sdk" ]; then
  echo "$sdk already exists; remove it to reinstall." >&2
  exit 1
fi

tmp=$(mktemp -d)
sdk_incomplete=
cleanup() {
  rm -rf "$tmp"
  # Leave nothing half-installed, so that this script can simply be run again.
  if [ -n "$sdk_incomplete" ]; then
    rm -rf "$sdk"
  fi
}
trap cleanup EXIT

# PyQRCode is only published as source, so it is the one package built here,
# with the setuptools pinned in build-constraints.txt.
# --clear replaces what an earlier failed run left.
uv venv --clear --python "$python_bin" "$root/.venv"
uv pip install --python "$root/.venv/bin/python" --require-hashes \
  --only-binary :all: --no-binary pyqrcode \
  --build-constraints "$root/tools/build-constraints.txt" \
  -r "$root/tools/requirements.txt"

curl --proto "=https" --proto-redir "=https" -fLSo "$tmp/core.tar.gz" "$url/sdk-core.tar.gz"
curl --proto "=https" --proto-redir "=https" -fLSo "$tmp/toolchain.tar.gz" "$url/toolchain-linux-x86_64.tar.gz"
printf '%s  %s\n' "$CORE_SHA256" "$tmp/core.tar.gz" \
  "$TOOLCHAIN_SHA256" "$tmp/toolchain.tar.gz" | sha256sum -c -

mkdir -p "$tmp/sdk/toolchain" "$persist/SDKs"
tar xzf "$tmp/core.tar.gz" -C "$tmp/sdk"
tar xzf "$tmp/toolchain.tar.gz" -C "$tmp/sdk/toolchain" --strip-components=1
# The build looks for this folder even with no JavaScript to bundle.
mkdir -p "$tmp/sdk/node_modules/.bin"
sdk_incomplete=1
mv "$tmp/sdk" "$sdk"
uv venv --python "$python_bin" "$sdk/.venv"
uv pip install --python "$sdk/.venv/bin/python" --require-hashes \
  --only-binary :all: -r "$root/tools/sdk-requirements.txt"
# pebble-tool 5.5.0 checks for this directory and creates it in separate
# steps. Prepare it before concurrent first-run account lookups can race.
mkdir -p -m 700 "$persist/oauth_firebase"
ln -sfn "$sdk" "$persist/SDKs/current"
sdk_incomplete=

echo "Done. Run: source .venv/bin/activate && pebble build"
