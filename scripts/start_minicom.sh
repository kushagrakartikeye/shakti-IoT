#!/usr/bin/env bash
set -euo pipefail

PORT="${1:-/dev/ttyUSB1}"
BAUD="${2:-115200}"

exec minicom -D "$PORT" -b "$BAUD"
