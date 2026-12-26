# Distribution notices

The [MIT license](LICENSE) covers the original Betalight code and launcher artwork.
The following components retain their own licenses. Keep these notices with the binary.

## Embedded components

* [LVGL 9.5.0](https://github.com/lvgl/lvgl/tree/v9.5.0), copyright 2025 LVGL Kft, [MIT](LICENSES/LVGL.txt). The application links a configured subset of LVGL.
* The 10, 12, 14 and 18 pixel LVGL fonts contain converted subsets of Montserrat Medium, copyright 2011 The Montserrat Project Authors, and Font Awesome 5 Free, copyright 2022 Fonticons, Inc. Both font components retain the SIL Open Font License 1.1. See [Montserrat](LICENSES/Montserrat.txt) and [Font Awesome](LICENSES/FontAwesome5.txt). The icons come from the font, not standalone SVGs. Font Awesome is a reserved font name of Fonticons, Inc.
* These notices come from the pinned LVGL source archive, including its scripts/built_in_font/font_license directory. The launcher icon and OSD graphics are drawn independently.

## Runtime dependencies

Betalight uses the system GNU C Library (libc and libm), copyright Free Software Foundation, Inc. and contributors, under [LGPL 2.1 or later](LICENSES/LGPL-2.1.txt). The ARM64 package uses dynamic linking and allows compatible replacements, modification for personal use and reverse engineering for debugging such changes. It also uses the system libstdc++ and libgcc_s (GCC Runtime Library Exception). The system libraries are supplied by the device OS. See the OS packages' copyright files under /usr/share/doc.

Camera preview starts a separately installed rpicam-vid or libcamera-vid process. The package does not distribute these tools.

## Interoperability

Betalight communicates with separately installed Betaflight firmware via MSP and CLI. The firmware and the official configurator are separate GPL projects. Their sources, logos, fonts and other assets are not included. [Protocol](https://github.com/betaflight/betaflight/tree/2026.6.2/src/main/msp) and [OSD](https://github.com/betaflight/betaflight/tree/2026.6.2/src/main/osd) references document the wire format and element identifiers. Betalight is independent of Betaflight and M5Stack.
