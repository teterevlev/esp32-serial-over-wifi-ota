#!/usr/bin/env bash
# Build, then OTA upload if the build succeeds.
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

DEVICE_ID="${1:?usage: $0 <device_id> [host|url]}"
OTA_TARGET="${2:-${DEVICE_ID}}"

"${ROOT_DIR}/scripts/build.sh" "${DEVICE_ID}"
"${ROOT_DIR}/scripts/upload-ota.sh" "${OTA_TARGET}" "${DEVICE_ID}"
