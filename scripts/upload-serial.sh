#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
SKETCH_DIR="${ROOT_DIR}"
BUILD_DIR="${ROOT_DIR}/build"
BIN_PATH="${BUILD_DIR}/esp32-serial-over-wifi-ota.ino.bin"
FQBN="esp32:esp32:esp32"
BOARD_OPTIONS="PartitionScheme=min_spiffs"

PORT="${1:?usage: $0 <serial_port>  (e.g. /dev/cu.usbserial-0001)}"

if [[ ! -f "${BIN_PATH}" ]]; then
  echo "Нет прошивки ${BIN_PATH} — сначала ./scripts/build.sh <id>"
  exit 1
fi

echo "==> Загрузка по Serial → ${PORT}"
arduino-cli upload \
  --fqbn "${FQBN}" \
  --board-options "${BOARD_OPTIONS}" \
  --port "${PORT}" \
  --input-dir "${BUILD_DIR}" \
  "${SKETCH_DIR}"

echo "==> Готово"
