# Building Betalight

## Build and validate

Linux or WSL with GNU Make, g++, g++-aarch64-linux-gnu, curl, dpkg-deb, qemu-user and Python 3 with Pillow. Run commands at the project root.

- `make` downloads and verifies the LVGL 9.5 source archive, builds LVGL and links LVGL into an AArch64 application. The target needs Debian 13 compatible system libraries (glibc 2.41, libstdc++ 14, libgcc-s1). For QEMU, the target sysroot is /usr/aarch64-linux-gnu.
- `make test` runs native C++ tests under ASan and UBSan, including pseudo-terminal serial framing, failed writes, calibration, OSD position bits, CLI parsing, YUV conversion and 3D rotations.
- `make screens` runs the ARM binary through QEMU, tests navigation and creates PNG captures.
- `make package` builds an ARM64 Debian package, checks APPLaunch paths and runs the extracted binary headlessly.
- Set `APPLAUNCH_HELPER` to the optional CardputerZero packaging helper. Without it, the script builds the same install layout directly.

The device backend expects a 320 × 170 RGB565 framebuffer (/dev/fb_lcd, ST7789 or panel-mipi-dbid) and evdev. Override detection with `LV_LINUX_FBDEV_DEVICE` or `BETALIGHT_KEYBOARD`. On hardware check launcher registration, display, keyboard, ESC, long Home, USB, power-cycle persistence and camera preview before relying on the app.

## Diagnostics and demo

Run `/usr/share/APPLaunch/bin/betalight --check-device` to test screen and keyboard access. The optional `--check-camera` diagnostic opens the real local camera twice, renders ten frames per pass in memory and prints counts and timing. It does not save images. The release video uses `--demo-frames` at 12 fps, rendered by the ARM app on the device with simulated inputs. No physical screen, camera or drone footage is included.

## Test coverage

The ARM64 package was installed on a CardputerZero. The framebuffer, keyboard and IMX219 camera passed on-device checks. Orientation was tested with an asymmetric image. An earlier build connected to a BETAFPVG473_V2. Rates, PID and OSD writes were tested with a simulated controller over a pseudo-terminal. Persistence on a physical controller after a power cycle remains unverified.

## References

[CardputerZero usage](https://docs.m5stack.com/en/compute/cardputerzero/usage) · [Betaflight safety](https://betaflight.com/docs/wiki/guides/current/Safety) · [MSP implementation](https://github.com/betaflight/betaflight/blob/2026.6.2/src/main/msp/msp.c) · [OSD encoding](https://github.com/betaflight/betaflight/blob/2026.6.2/src/main/osd/osd.h) · [Betaflight app](https://app.betaflight.com/) · [Camera tools](https://www.raspberrypi.com/documentation/accessories/camera-software.html)
