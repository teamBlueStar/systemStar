#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SYSTEMSTAR_BUILD_DIR:-"$ROOT_DIR/build"}"
CONFIG_FILE="${SYSTEMSTAR_CONFIG:-"$ROOT_DIR/config/systemstar.conf.example"}"

if [[ -z "${SYSTEMSTAR_MOBILE_TOKEN:-}" || ${#SYSTEMSTAR_MOBILE_TOKEN} -lt 32 ]]; then
  echo "Define SYSTEMSTAR_MOBILE_TOKEN (mínimo 32 caracteres) antes de iniciar." >&2
  exit 2
fi
if [[ -z "${SYSTEMSTAR_DASHBOARD_TOKEN:-}" || ${#SYSTEMSTAR_DASHBOARD_TOKEN} -lt 32 ]]; then
  echo "Define SYSTEMSTAR_DASHBOARD_TOKEN (mínimo 32 caracteres) antes de iniciar." >&2
  exit 2
fi
if [[ "$SYSTEMSTAR_MOBILE_TOKEN" == "$SYSTEMSTAR_DASHBOARD_TOKEN" ]]; then
  echo "Los tokens móvil y dashboard deben ser distintos." >&2
  exit 2
fi

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DSYSTEMSTAR_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR" --target systemStar --parallel

cd "$ROOT_DIR"
exec "$BUILD_DIR/systemStar" --config "$CONFIG_FILE" "$@"
