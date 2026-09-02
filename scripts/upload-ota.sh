#!/usr/bin/env bash
# Same endpoint as web drag-and-drop: POST /update, field "firmware".
# One attempt — failure means a real problem (do not mask with retries).
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
BUILD_DIR="${ROOT_DIR}/build"

TARGET="${1:?usage: $0 <device_id|host|url> [firmware_id]}"
FIRMWARE_ID="${2:-}"

resolve_host_to_ip() {
  local host="$1"
  host="${host%.}"
  python3 - "$host" <<'PY'
import socket, sys
host = sys.argv[1]
infos = socket.getaddrinfo(host, 80, socket.AF_INET, socket.SOCK_STREAM)
print(infos[0][4][0])
PY
}

if [[ "${TARGET}" == http://* || "${TARGET}" == https://* ]]; then
  OTA_URL="${TARGET}"
elif [[ "${TARGET}" == *.* ]]; then
  if [[ "${TARGET}" == *.local ]]; then
    echo "==> Resolving ${TARGET}…"
    IP="$(resolve_host_to_ip "${TARGET}")"
    echo "    → ${IP}"
    OTA_URL="http://${IP}/update"
  else
    OTA_URL="http://${TARGET}/update"
  fi
else
  HOST="oleg-maket-${TARGET}.local"
  FIRMWARE_ID="${FIRMWARE_ID:-${TARGET}}"
  echo "==> Resolving ${HOST}…"
  IP="$(resolve_host_to_ip "${HOST}")"
  echo "    → ${IP}"
  OTA_URL="http://${IP}/update"
fi

if [[ -n "${FIRMWARE_ID}" && -f "${BUILD_DIR}/esp32-serial-over-wifi-ota-${FIRMWARE_ID}.bin" ]]; then
  BIN_PATH="${BUILD_DIR}/esp32-serial-over-wifi-ota-${FIRMWARE_ID}.bin"
elif [[ -f "${BUILD_DIR}/esp32-serial-over-wifi-ota.ino.bin" ]]; then
  BIN_PATH="${BUILD_DIR}/esp32-serial-over-wifi-ota.ino.bin"
else
  echo "No firmware in ${BUILD_DIR}/ — run ./scripts/build.sh <id> first"
  exit 1
fi

BIN_SIZE="$(wc -c < "${BIN_PATH}" | tr -d ' ')"
echo "==> OTA → ${OTA_URL}"
echo "    firmware: ${BIN_PATH}  (${BIN_SIZE} bytes)"

TMP_RESP="$(mktemp)"
TMP_ERR="$(mktemp)"
cleanup() { rm -f "${TMP_RESP}" "${TMP_ERR}"; }
trap cleanup EXIT

# Disable Expect: 100-continue — ESP WebServer often mishandles it; browsers don't send it.
set +e
HTTP_CODE="$(curl -sS -o "${TMP_RESP}" -w '%{http_code}' \
  -X POST \
  -H 'Expect:' \
  -F "firmware=@${BIN_PATH};filename=firmware.bin" \
  --connect-timeout 15 \
  --max-time 300 \
  "${OTA_URL}" 2>"${TMP_ERR}")"
CURL_RC=$?
set -e

RESP="$(cat "${TMP_RESP}" 2>/dev/null || true)"
ERR="$(cat "${TMP_ERR}" 2>/dev/null || true)"
if [[ -n "${ERR}" ]]; then
  echo "    curl: ${ERR}"
fi
echo "    HTTP ${HTTP_CODE}: ${RESP}"

if [[ "${CURL_RC}" -eq 0 && "${HTTP_CODE}" == "200" ]]; then
  echo "==> OTA OK — device rebooting"
  exit 0
fi

echo "OTA failed (no retries — fix device/network/firmware)"
exit 1
