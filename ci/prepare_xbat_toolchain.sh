#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cache_root="${CI_TOOLCHAIN_CACHE_DIR:-/opt/xbat-ci-toolchains}"
sdk_url="${XBAT_SDK_URL:?XBAT_SDK_URL is required}"
sdk_sha="${XBAT_SDK_SHA256:?XBAT_SDK_SHA256 is required}"
cmake_url="${XBAT_CMAKE_URL:?XBAT_CMAKE_URL is required}"
cmake_sha="${XBAT_CMAKE_SHA256:?XBAT_CMAKE_SHA256 is required}"
glibc_url="${XBAT_GLIBC_URL:?XBAT_GLIBC_URL is required}"
glibc_sha="${XBAT_GLIBC_SHA256:?XBAT_GLIBC_SHA256 is required}"
output_dir="$repo_root/ci-output/xbat"
env_file="$output_dir/toolchain.env"
report_file="$output_dir/toolchain.txt"

if ! mkdir -p "$cache_root/downloads" "$cache_root/extracted" 2>/dev/null; then
  cache_root="$repo_root/.ci-cache/toolchains"
  mkdir -p "$cache_root/downloads" "$cache_root/extracted"
fi
mkdir -p "$output_dir"

download_file() {
  local url="$1"
  local destination="$2"
  local temporary="${destination}.partial.${CI_JOB_ID:-$$}"

  rm -f "$temporary"
  if command -v curl >/dev/null 2>&1; then
    curl --fail --location --retry 3 --connect-timeout 15 \
      --output "$temporary" "$url"
  elif command -v wget >/dev/null 2>&1; then
    wget --tries=3 --timeout=30 --output-document="$temporary" "$url"
  else
    echo "curl or wget is required to download the xbat CI tools." >&2
    exit 1
  fi
  mv "$temporary" "$destination"
}

prepare_archive() {
  local name="$1"
  local url="$2"
  local expected_sha="$3"
  local archive="$4"
  local extract_dir="$5"
  local marker="$extract_dir/.ci-extracted"

  if [ -f "$marker" ] && [ "$(cat "$marker")" = "$expected_sha" ]; then
    return
  fi

  if [ ! -s "$archive" ]; then
    echo "Downloading $name from $url"
    download_file "$url" "$archive"
  else
    echo "Using cached $name archive: $archive"
  fi

  if ! printf '%s  %s\n' "$expected_sha" "$archive" | sha256sum --check -; then
    echo "Cached $name checksum failed; downloading it again."
    rm -f "$archive"
    download_file "$url" "$archive"
    printf '%s  %s\n' "$expected_sha" "$archive" | sha256sum --check -
  fi

  local staging="${extract_dir}.partial.${CI_JOB_ID:-$$}"
  rm -rf "$staging"
  mkdir -p "$staging"
  tar -xzf "$archive" -C "$staging"
  printf '%s\n' "$expected_sha" >"$staging/.ci-extracted"
  rm -rf "$extract_dir"
  mkdir -p "$(dirname "$extract_dir")"
  mv "$staging" "$extract_dir"
}

sdk_archive="$cache_root/downloads/sdk-xbm-$sdk_sha.tgz"
sdk_extract_dir="$cache_root/extracted/sdk-xbm/$sdk_sha"
prepare_archive "xbat ARM SDK" "$sdk_url" "$sdk_sha" \
  "$sdk_archive" "$sdk_extract_dir"

sdk_compiler="$(find -L "$sdk_extract_dir" -type f \
  -path '*/bin/arm-linux-gcc' -perm -u+x 2>/dev/null | head -n 1 || true)"
if [ -z "$sdk_compiler" ]; then
  echo "The xbat SDK archive does not contain bin/arm-linux-gcc." >&2
  exit 1
fi
sdk_root="$(dirname "$(dirname "$sdk_compiler")")"

relocate_sdk() {
  local location_file="$sdk_root/share/buildroot/sdk-location"
  local old_path

  for old_path in "$(cat "$location_file" 2>/dev/null || true)" "/usr/local/sdk-xbm"; do
    if [ -z "$old_path" ] || [ "$old_path" = "$sdk_root" ]; then
      continue
    fi
    while IFS= read -r file_path; do
      sed -i "s|$old_path|$sdk_root|g" "$file_path"
    done < <(grep -Ilr -- "$old_path" "$sdk_root" 2>/dev/null || true)
  done
  printf '%s\n' "$sdk_root" >"$location_file"
}

relocate_sdk

for tool in arm-linux-gcc arm-linux-g++ arm-linux-strip \
            arm-xbrother-linux-gnueabi-strip pkg-config; do
  if [ ! -x "$sdk_root/bin/$tool" ]; then
    echo "The xbat SDK is missing executable bin/$tool." >&2
    exit 1
  fi
done

glibc_archive="$cache_root/downloads/glibc-$glibc_sha.tgz"
glibc_extract_dir="$cache_root/extracted/glibc/$glibc_sha"
prepare_archive "linker glibc runtime" "$glibc_url" "$glibc_sha" \
  "$glibc_archive" "$glibc_extract_dir"
glibc_loader="$(find "$glibc_extract_dir" -type f \
  -name 'ld-linux-x86-64.so.2' -perm -u+x 2>/dev/null | head -n 1 || true)"
if [ -z "$glibc_loader" ]; then
  echo "The glibc runtime archive does not contain ld-linux-x86-64.so.2." >&2
  exit 1
fi
glibc_root="$(dirname "$glibc_loader")"

linker="$sdk_root/arm-xbrother-linux-gnueabi/bin/ld"
real_linker="${linker}.ci-real"
if [ ! -f "$real_linker" ]; then
  mv "$linker" "$real_linker"
fi
cat >"${linker}.partial" <<EOF
#!/bin/sh
exec "$glibc_loader" --library-path "$glibc_root" "$real_linker" "\$@"
EOF
chmod +x "${linker}.partial"
mv "${linker}.partial" "$linker"

cmake_archive="$cache_root/downloads/cmake-$cmake_sha.tar.gz"
cmake_extract_dir="$cache_root/extracted/cmake/$cmake_sha"
prepare_archive "CMake" "$cmake_url" "$cmake_sha" \
  "$cmake_archive" "$cmake_extract_dir"
cmake_binary="$(find "$cmake_extract_dir" -type f -path '*/bin/cmake' \
  -perm -u+x 2>/dev/null | head -n 1 || true)"
if [ -z "$cmake_binary" ]; then
  echo "The CMake archive does not contain an executable bin/cmake." >&2
  exit 1
fi

test_dir="$(mktemp -d)"
trap 'rm -rf "$test_dir"' EXIT
printf 'int main(void) { return 0; }\n' >"$test_dir/toolchain-test.c"
"$sdk_root/bin/arm-linux-gcc" "$test_dir/toolchain-test.c" \
  -o "$test_dir/toolchain-test"
"$sdk_root/bin/arm-linux-strip" "$test_dir/toolchain-test"
"$sdk_root/bin/arm-linux-strip" --version >/dev/null

{
  printf 'export SDK_XBM_ROOT=%q\n' "$sdk_root"
  printf 'export CMAKE=%q\n' "$cmake_binary"
  printf 'export ARM_STRIP=%q\n' "$sdk_root/bin/arm-linux-strip"
  printf 'export PATH=%q:$PATH\n' "$sdk_root/bin"
} >"$env_file"

{
  echo "cache_root=$cache_root"
  echo "sdk_root=$sdk_root"
  echo "sdk_sha256=$sdk_sha"
  "$sdk_root/bin/arm-linux-gcc" --version 2>&1 | sed -n '1p'
  "$sdk_root/bin/arm-linux-g++" --version 2>&1 | sed -n '1p'
  "$sdk_root/bin/arm-linux-strip" --version 2>&1 | sed -n '1p'
  echo "linker_glibc=$glibc_root"
  "$linker" --version 2>&1 | sed -n '1p'
  echo "cmake=$cmake_binary"
  "$cmake_binary" --version 2>&1 | sed -n '1p'
  file "$test_dir/toolchain-test"
} | tee "$report_file"
