#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
output_dir="$repo_root/ci-output/xbat"
toolchain_env="$output_dir/toolchain.env"
build_log="$output_dir/build.log"
tag="${CI_COMMIT_TAG:-}"

mkdir -p "$output_dir"

if [ -z "$tag" ]; then
  echo "xbat CI can only run for a Git Tag." >&2
  exit 1
fi
case "$tag" in
  *[!A-Za-z0-9._+-]*)
    echo "Unsupported xbat Tag: $tag" >&2
    exit 1
    ;;
esac
if [ ! -s "$toolchain_env" ]; then
  echo "Missing toolchain environment: $toolchain_env" >&2
  exit 1
fi
if ! git -C "$repo_root" tag --points-at HEAD | grep -Fxq "$tag"; then
  echo "CI Tag $tag does not point to the checked-out commit." >&2
  exit 1
fi

# shellcheck disable=SC1090
source "$toolchain_env"
export PATH="$(dirname "$CMAKE"):$SDK_XBM_ROOT/bin:$PATH"

{
  echo "tag=$tag"
  echo "commit=$(git -C "$repo_root" rev-parse HEAD)"
  echo "sdk_root=$SDK_XBM_ROOT"
  echo "cmake=$CMAKE"
  echo "arm_strip=$ARM_STRIP"
} >"$output_dir/build-info.txt"

cd "$repo_root"
./build-ARM.sh 2>&1 | tee "$build_log"

package="$repo_root/dist/ARM-${tag}_XBAT.tgz"
checksum="$repo_root/dist/ARM-${tag}_XBAT.md5"
if [ ! -s "$package" ] || [ ! -s "$checksum" ]; then
  echo "xbat build completed without the expected Tag package." >&2
  exit 1
fi

(
  cd "$repo_root/dist"
  md5sum --check "$(basename "$checksum")"
)

{
  find "$repo_root/dist" -maxdepth 1 -type f \
    \( -name '*.tgz' -o -name '*.md5' -o -name xbat \) \
    -printf '%f %s bytes\n' | sort
  sha256sum "$package" "$checksum"
  file "$repo_root/dist/xbat"
} | tee "$output_dir/artifacts.txt"
