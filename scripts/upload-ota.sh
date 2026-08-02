#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BIN_PATH="${ROOT_DIR}/build/esp32-serial-over-wifi-ota.ino.bin"

TARGET="${1:?usage: $0 <device_id|host|url>}"

if [[ "${TARGET}" == http://* || "${TARGET}" == https://* ]]; then
  OTA_URL="${TARGET}"
elif [[ "${TARGET}" == *.* ]]; then
  OTA_URL="http://${TARGET}/update"
else
  OTA_URL="http://oleg-maket-${TARGET}.local/update"
fi

if [[ ! -f "${BIN_PATH}" ]]; then
  echo "Нет прошивки ${BIN_PATH} — сначала ./scripts/build.sh <id>"
  exit 1
fi

echo "==> OTA → ${OTA_URL}"

HTTP_CODE="$(curl -sS -o /tmp/esp32-ota-response.txt -w '%{http_code}' \
  -X POST \
  -F "firmware=@${BIN_PATH};filename=firmware.bin" \
  --connect-timeout 10 \
  --max-time 180 \
  "${OTA_URL}" || true)"

RESP="$(cat /tmp/esp32-ota-response.txt 2>/dev/null || true)"
echo "    HTTP ${HTTP_CODE}: ${RESP}"

if [[ "${HTTP_CODE}" != "200" ]]; then
  echo "OTA не удалась"
  exit 1
fi

echo "==> OTA принята, устройство перезагружается"
