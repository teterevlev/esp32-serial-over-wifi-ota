#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH_DIR="${ROOT_DIR}"
BUILD_DIR="${ROOT_DIR}/build"
BIN_PATH="${BUILD_DIR}/esp32-serial-over-wifi-ota.ino.bin"
FQBN="esp32:esp32:esp32"
BOARD_OPTIONS="PartitionScheme=min_spiffs"

PORT="${1:?usage: $0 <serial_port>  (e.g. /dev/cu.usbserial-0001)}"

# Accept short names: usbserial-0001 / cu.usbserial-0001 / tty.usbserial-0001
if [[ "${PORT}" != /* ]]; then
  PORT="/dev/${PORT}"
fi
# macOS: prefer cu.* (callout) over tty.* — tty blocks until DCD and breaks esptool
if [[ "${PORT}" == /dev/tty.* ]]; then
  PORT="/dev/cu.${PORT#/dev/tty.}"
fi

if [[ ! -e "${PORT}" ]]; then
  echo "Port not found: ${PORT}"
  echo "Available:"
  ls -1 /dev/cu.* 2>/dev/null || true
  exit 1
fi

if [[ ! -f "${BIN_PATH}" ]]; then
  echo "No firmware at ${BIN_PATH} — run ./scripts/build.sh <id> first"
  exit 1
fi

echo "==> Serial upload → ${PORT}"
arduino-cli upload \
  --fqbn "${FQBN}" \
  --board-options "${BOARD_OPTIONS}" \
  --port "${PORT}" \
  --input-dir "${BUILD_DIR}" \
  "${SKETCH_DIR}"

echo "==> Done"
