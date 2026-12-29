#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
BUILD_DIR="${SYSTEMSTAR_BUILD_DIR:-"$ROOT_DIR/build"}"
CONFIG_FILE="${SYSTEMSTAR_CONFIG:-"$ROOT_DIR/config/systemstar.conf.example"}"

cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DSYSTEMSTAR_BUILD_TESTS=OFF
cmake --build "$BUILD_DIR" --target systemStar --parallel

exec "$BUILD_DIR/systemStar" --config "$CONFIG_FILE" "$@"
