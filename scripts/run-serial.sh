#!/usr/bin/env bash
# Build, then flash over USB if the build succeeds.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

DEVICE_ID="${1:?usage: $0 <device_id> <serial_port>}"
PORT="${2:?usage: $0 <device_id> <serial_port>}"

"${ROOT_DIR}/scripts/build.sh" "${DEVICE_ID}"
"${ROOT_DIR}/scripts/upload-serial.sh" "${PORT}"
