#!/bin/bash
set -euo pipefail
mkdir -p build
archive=build/lvgl.tar.gz
if [ ! -f "$archive" ]; then
    curl -fsSL https://codeload.github.com/lvgl/lvgl/tar.gz/refs/tags/v9.5.0 -o "$archive"
fi
echo "34a955cdf3a2d005507b704e87357af669a114523b6d3f77b5344fdc68717bc6  $archive" | sha256sum -c -
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
tar -xzf "$archive" -C "$tmp" lvgl-9.5.0/src lvgl-9.5.0/lvgl_private.h lvgl-9.5.0/lvgl.h lvgl-9.5.0/lv_version.h lvgl-9.5.0/LICENCE.txt
cp lv_conf.h "$tmp/"
dest=$PWD/build
cd "$tmp/lvgl-9.5.0"
mkdir -p "$dest/include"
cp LICENCE.txt "$dest/"
tar -cf - lvgl.h lv_version.h $(find src -type f -name '*.h') | tar -xf - -C "$dest/include"
find src -name '*.c' -print0 | xargs -0 -P 10 -n 16 aarch64-linux-gnu-gcc -std=gnu11 -Os -ffunction-sections -fdata-sections -I.. -DLV_CONF_INCLUDE_SIMPLE -c
aarch64-linux-gnu-ar rcs "$dest/liblvgl.a" ./*.o
