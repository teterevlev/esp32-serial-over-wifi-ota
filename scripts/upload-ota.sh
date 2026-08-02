#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"

TARGET="${1:?usage: $0 <device_id|host|url> [firmware_id]}"
FIRMWARE_ID="${2:-}"

if [[ "${TARGET}" == http://* || "${TARGET}" == https://* ]]; then
  OTA_URL="${TARGET}"
elif [[ "${TARGET}" == *.* ]]; then
  OTA_URL="http://${TARGET}/update"
else
  OTA_URL="http://oleg-maket-${TARGET}.local/update"
  FIRMWARE_ID="${FIRMWARE_ID:-${TARGET}}"
fi

if [[ -n "${FIRMWARE_ID}" && -f "${BUILD_DIR}/esp32-serial-over-wifi-ota-${FIRMWARE_ID}.bin" ]]; then
  BIN_PATH="${BUILD_DIR}/esp32-serial-over-wifi-ota-${FIRMWARE_ID}.bin"
elif [[ -f "${BUILD_DIR}/esp32-serial-over-wifi-ota.ino.bin" ]]; then
  BIN_PATH="${BUILD_DIR}/esp32-serial-over-wifi-ota.ino.bin"
else
  echo "No firmware in ${BUILD_DIR}/ — run ./scripts/build.sh <id> first"
  exit 1
fi

echo "==> OTA → ${OTA_URL}"
echo "    firmware: ${BIN_PATH}"

HTTP_CODE="$(curl -sS -o /tmp/esp32-ota-response.txt -w '%{http_code}' \
  -X POST \
  -F "firmware=@${BIN_PATH};filename=firmware.bin" \
  --connect-timeout 10 \
  --max-time 180 \
  "${OTA_URL}" || true)"

RESP="$(cat /tmp/esp32-ota-response.txt 2>/dev/null || true)"
echo "    HTTP ${HTTP_CODE}: ${RESP}"

if [[ "${HTTP_CODE}" != "200" ]]; then
  echo "OTA failed"
  exit 1
fi

echo "==> OTA accepted, device is rebooting"
