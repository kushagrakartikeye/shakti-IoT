#!/usr/bin/env bash
set -euo pipefail

SDK_DIR="${1:-$HOME/shakti-sdk}"
APP_NAME="${2:-weatherstation}"
TARGET="${3:-artix7_100t}"

if [[ ! -d "$SDK_DIR" ]]; then
  echo "Error: Shakti SDK directory not found at: $SDK_DIR" >&2
  exit 1
fi

cd "$SDK_DIR"
make software PROGRAM="$APP_NAME" TARGET="$TARGET"
