#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH_DIR="${ROOT_DIR}"
BUILD_DIR="${ROOT_DIR}/build"
FQBN="esp32:esp32:esp32"
BOARD_OPTIONS="PartitionScheme=min_spiffs"
BIN_NAME="esp32-serial-over-wifi-ota.ino.bin"

DEVICE_ID="${1:?usage: $0 <device_id>}"
HOSTNAME="oleg-maket-${DEVICE_ID}"
CPP_FLAGS="-DDEVICE_ID=${DEVICE_ID}"

mkdir -p "${BUILD_DIR}"
"${ROOT_DIR}/scripts/embed-web.sh"
arduino-cli lib install WebSockets >/dev/null

echo "==> Building ${HOSTNAME}"
arduino-cli compile \
  --fqbn "${FQBN}" \
  --board-options "${BOARD_OPTIONS}" \
  --build-property "compiler.cpp.extra_flags=${CPP_FLAGS}" \
  --build-property "compiler.c.extra_flags=${CPP_FLAGS}" \
  --output-dir "${BUILD_DIR}" \
  --warnings default \
  "${SKETCH_DIR}"

echo "==> Done: ${BUILD_DIR}/${BIN_NAME}"
ls -lh "${BUILD_DIR}/${BIN_NAME}"
