#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$repo_root"

if [ -n "${CI_COMMIT_TAG:-}" ]; then
  VERSION="$CI_COMMIT_TAG"
else
  VERSION="$(git describe --tags --exact-match HEAD 2>/dev/null ||
    git describe --tags HEAD | awk -F '-' '{print $1}')"
fi

case "$VERSION" in
  ""|*[!A-Za-z0-9._+-]*)
    echo "Unsupported xbat package version: $VERSION" >&2
    exit 1
    ;;
esac

PACKAGE="ARM-${VERSION}_XBAT.tgz"
MD5="ARM-${VERSION}_XBAT.md5"
DIST="$repo_root/dist"
BUILD_DIR="$repo_root/build-arm"
CMAKE_BIN="${CMAKE:-cmake}"
BUILD_JOBS="${CI_BUILD_JOBS:-8}"
STRIP_BIN="${ARM_STRIP:-arm-linux-strip}"

if [[ "$STRIP_BIN" == */* ]]; then
  if [ ! -x "$STRIP_BIN" ]; then
    echo "ARM strip tool is not executable: $STRIP_BIN" >&2
    exit 1
  fi
else
  STRIP_BIN="$(command -v "$STRIP_BIN" || true)"
  if [ -z "$STRIP_BIN" ]; then
    echo "arm-linux-strip is required to build the xbat package." >&2
    exit 1
  fi
fi

rm -rf "$DIST" "$BUILD_DIR"
mkdir -p "$DIST" "$BUILD_DIR"

"$CMAKE_BIN" \
  -S "$repo_root" \
  -B "$BUILD_DIR" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE="$repo_root/toolchain-xbm.cmake"
"$CMAKE_BIN" --build "$BUILD_DIR" --parallel "$BUILD_JOBS"

if [ ! -x "$BUILD_DIR/xbat" ]; then
  echo "ARM build completed without build-arm/xbat." >&2
  exit 1
fi

if command -v dump_syms >/dev/null 2>&1 &&
   dump_syms "$BUILD_DIR/xbat" >"$BUILD_DIR/xbat.sym" 2>/dev/null; then
  SYMBOS_PATH="$(awk 'NR == 1 {print $4}' "$BUILD_DIR/xbat.sym")"
  if [ -n "$SYMBOS_PATH" ]; then
    mkdir -p "$BUILD_DIR/symbols/xbat/$SYMBOS_PATH"
    mv "$BUILD_DIR/xbat.sym" "$BUILD_DIR/symbols/xbat/$SYMBOS_PATH/"
  fi
else
  rm -f "$BUILD_DIR/xbat.sym"
  echo "Host dump_syms is unavailable; continuing without a symbol file."
fi

"$STRIP_BIN" "$BUILD_DIR/xbat"

cp -f "$BUILD_DIR/xbat" "$DIST/"
cp -a "$repo_root/www" "$DIST/"

(
  cd "$DIST"
  tar -czf "$PACKAGE" www xbat
  md5sum "$PACKAGE" >"$MD5"
  md5sum --check "$MD5"
)

printf 'Built %s\n' "$DIST/$PACKAGE"
printf 'Built %s\n' "$DIST/$MD5"
