#!/bin/bash
set -euo pipefail
version=0.2.0
mkdir -p dist
tmp=$(mktemp -d)
trap 'rm -rf -- "$tmp"' EXIT
pkg="$tmp/debian-betalight"
root="$pkg/usr/share/APPLaunch"
icon=applaunch/share/images/betalight.png
description="Offline Betaflight field configurator for CardputerZero"
maintainer="sativalius <168334633+sativalius@users.noreply.github.com>"
if [ -n "${APPLAUNCH_HELPER:-}" ]; then
    python3 "$APPLAUNCH_HELPER" --app-name Betalight --binary build/betalight \
        --version "$version" --icon "$icon" --out "$tmp" --description "$description" --maintainer "$maintainer"
else
    mkdir -p "$pkg/DEBIAN"
    printf 'Package: betalight\nVersion: %s\nArchitecture: arm64\nMaintainer: %s\nSection: APPLaunch\nPriority: optional\nDescription: %s\n' \
        "$version" "$maintainer" "$description" > "$pkg/DEBIAN/control"
fi
mkdir -p "$root"/{bin,applications,share/images}
install -m 755 build/betalight "$root/bin/betalight"
aarch64-linux-gnu-strip "$root/bin/betalight"
install -m 644 "$icon" "$root/share/images/"
tr -d '\r' < applaunch/applications/betalight.desktop > "$root/applications/betalight.desktop"
doc="$pkg/usr/share/doc/betalight"
mkdir -p "$doc/LICENSES"
cmp build/LICENCE.txt LICENSES/LVGL.txt
fonts=lvgl-9.5.0/scripts/built_in_font/font_license
tar -xOf build/lvgl.tar.gz "$fonts/Montserrat/OFL.txt" | cmp LICENSES/Montserrat.txt -
tar -xOf build/lvgl.tar.gz "$fonts/FontAwesome5/LICENSE.txt" | cmp LICENSES/FontAwesome5.txt -
test -s LICENSES/LGPL-2.1.txt
install -m644 LICENSE THIRD_PARTY.md "$doc/"
install -m644 LICENSES/*.txt "$doc/LICENSES/"
cat LICENSE THIRD_PARTY.md LICENSES/*.txt > "$doc/copyright"
sed -i '/^Depends:/d; /^$/d' "$pkg/DEBIAN/control"
printf 'Depends: libc6 (>= 2.41), libstdc++6 (>= 14), libgcc-s1\n' >> "$pkg/DEBIAN/control"
bin="$root/bin/betalight"
aarch64-linux-gnu-readelf -d "$bin" | grep 'NEEDED.*libc.so.6'
if aarch64-linux-gnu-readelf -V "$bin" | grep -E 'GLIBC_2\.(4[2-9]|[5-9][0-9])|GLIBCXX_3\.4\.(3[5-9]|[4-9][0-9])'; then
    echo "Runtime too new for the target" >&2
    exit 1
fi
install -m644 README.md "$pkg/usr/share/doc/betalight/"
chmod 755 "$pkg" "$pkg/DEBIAN"
deb="dist/betalight_${version}_arm64.deb"
dpkg-deb --root-owner-group -Zxz --build "$pkg" "$deb"
dpkg-deb --info "$deb"
dpkg-deb --contents "$deb"
dpkg-deb -x "$deb" "$tmp/check"
cd "$tmp/check/usr/share/APPLaunch"
desktop=applications/betalight.desktop
grep -qx 'Terminal=false' "$desktop"
grep -qx 'Name=Betalight' "$desktop"
bin=$(sed -n 's/^Exec=//p' "$desktop")
test -x "$bin"
test -s "$(sed -n 's/^Icon=//p' "$desktop")"
mkdir "$tmp/frames"
qemu-aarch64 -L /usr/aarch64-linux-gnu "$bin" --screens "$tmp/frames"
test -s "$tmp/frames/orientation.ppm"
