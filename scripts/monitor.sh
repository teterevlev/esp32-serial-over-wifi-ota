#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PORT="${1:?usage: $0 <serial_port>  (e.g. /dev/cu.usbserial-0001)}"

cd "${ROOT_DIR}"
exec arduino-cli monitor --port "${PORT}" --config baudrate=115200
