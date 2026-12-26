# Betalight

An independent English-language field configurator for Betaflight on the M5Stack CardputerZero. Version 0.2.0 is a **beta**. It uses a native 320 × 170 LVGL interface. The drone runs its own Betaflight firmware.

![Home](screenshots/home.png) ![3D orientation](screenshots/orientation.png)
![Rates](screenshots/rates.png) ![OSD](screenshots/osd.png)

## First use

1. Download [the ARM64 beta](https://github.com/sativalius/betalight/releases/tag/v0.2.0) or build it locally. Copy `betalight_0.2.0_arm64.deb` to the CardputerZero and run `sudo apt install ./betalight_0.2.0_arm64.deb` there. If the entry does not appear, run `sudo systemctl restart APPLaunch.service`.
2. Open **Betalight** and press **M** for a demo. Demo edits only last until disconnect. Camera preview can still use the real local camera if you press **C**.
3. **Remove propellers, disconnect the flight battery and turn the ARM switch off.** Use a USB-powered FC on the bench. Some peripherals will be unavailable on USB alone. Close other configurators. Keep the switch off throughout setup and disconnect.
4. Set the CardputerZero USB Switch to **Host**. Connect the FC to USB-A or USB-C1 with a data cable. Select the correct port with A/D, then OK. The port list refreshes automatically. R rescans and reconnects. A lost USB connection clears the editing session and never replays pending writes. If no port appears, check the data cable and host mode. A power LED alone does not confirm a USB connection. The app scans ttyACM and ttyUSB devices and speaks MSP v1 at 115200. Use the FC's USB port, not a DisplayPort or telemetry connection.
5. Make a backup, then verify every change against the official Betaflight app before flight. Test with the props removed. After any failed write, unexpected exit, or lost connection, power cycle the FC and verify all profiles, settings and arming status. A failed operation may have changed RAM or flash.

## Keyboard

| Key | Action |
| --- | --- |
| WASD, arrows, F/X | Move through the UI. F/X selects previous or next row |
| 1 through 6 | Open a home tile |
| A/D, Q/E | Adjust by one or ten steps |
| U | Restore the current item's original value |
| OK / Enter | Open or review edits |
| Y | Confirm the displayed action |
| ESC | Cancel or go back. Hold for 0.9 seconds to quit |
| Z | Search in OSD or expert settings. Type part of a name, then OK. ESC clears the filter |

**Rates and PID tuning.** Edit the current rate model, roll/pitch/yaw limits, expo, throttle parameters and basic P/I/D gains. Switch the active rate and PID profiles under More. The graph shows positive stick travel and angular velocity in degrees per second. Quick uses the default expo algorithm as an approximation. Changing the rate model itself is an expert setting. The app does not convert values between models.

**Calibrate.** The yellow end of the quad points forward. The tail has red markers. The attitude display uses FC roll, pitch and yaw before and during calibration. R recenters the view without changing the FC. Readouts stay in FC coordinates. Yaw can drift without a heading reference. Accelerometer calibration requires a level, stationary drone. For compass calibration, start rotating immediately on all axes. The timer allows for the firmware's movement detection period. An acknowledged request and expired timer do not establish calibration quality. Verify the readings after calibration. ACC trim is a separate editor.

**OSD editor.** The grid uses the FC canvas size. F/X selects an item, A/D skips five, P cycles the profile being edited and Space toggles visibility. OK picks up the item and makes it visible. Use WASD to move, OK to place, ESC to cancel the move. B reviews changes and Y saves. Position is shared across OSD profiles. Visibility is per profile. V opens a full-screen preview with only visible elements. V or ESC returns to editing. An amber item marks the edit selection even when hidden. The editor draws its own glyphs at the positions reported by the FC, including a moving horizon, crosshair, sidebars, stick overlays and compass tape. It uses USB telemetry for values such as voltage, current, throttle, GPS and attitude. A dash or a name followed by dashes marks unavailable data. Timers, warning text, digital link quality and some vendor-specific items cannot be reproduced from standard USB telemetry. Unit conversions, font widths, receiver scaling and horizon limits can differ from the actual OSD. Verify the layout in your goggles.

Press **C** while selecting or moving an item to toggle the Cardputer's camera behind the OSD. This is a local preview only. No video is saved, transmitted, or obtained from the drone. The optional camera feature needs a working `/usr/bin/rpicam-vid` or `/usr/bin/libcamera-vid` with YUV420 output. If missing, install the camera tools for your OS image (typically `rpicam-apps` on Raspberry Pi OS). The grid remains available when the camera is absent or busy. Allow up to 15 seconds for startup. Close other camera apps and press C again to retry.

**Live data.** Read receiver bars, attitude, battery, arming blocks, raw sensors, GPS, mode ranges, motor output values, filters, failsafe, VTX and flash usage. Some screens require firmware features or attached sensors. No motor commands are sent.

**More.** Profiles, deadband, ACC trim, expert settings, backup and controls. Expert mode uses Betaflight's interactive CLI to fetch `get`. Search for e.g. `gyro`, `vtx`, `osd`, `failsafe`, `blackbox` or `battery`. Simple numeric ranges and supported choice lists are editable. Strings, arrays and unknown formats are read-only. Firmware limits alone cannot guarantee a safe configuration. Only edit settings you understand. The FC reboots on CLI exit or save. Reconnect and verify saved values after reboot.

**Create backup** exports the FC's `diff all` text under `$HOME/Betalight` for the launcher account (often `/root/Betalight`). It can contain device identifiers and personal settings. Keep it private. This is a configuration difference file, not a firmware image. Review it in the official app before using it on matching hardware and firmware.

## Scope and compatibility

Designed for BTFL MSP API 1.46–1.49. Other versions are rejected. On a CardputerZero with a panel-mipi-dbid display, package installation, APPLaunch startup, RGB565 framebuffer access, evdev keyboard access and the headless demo passed. The 3D demo frame matched the QEMU render. A previous build connected to a BETAFPVG473_V2. The 0.2.0 camera path passed repeated headless tests on the CardputerZero with an IMX219. Configuration writes have been tested against a simulated controller over a pseudo-terminal. Real-flight-controller writes and power-cycle persistence still need bench verification. Board builds and vendor forks can differ. The app checks disarmed state and requests an MSP arming block before calibration, CLI entry and configuration writes. MSP edits check source data and profile consistency and read the values back before and after the EEPROM command. Acknowledgements cannot prove persistence across power loss. An interrupted write may leave the MSP arming block set. Do not bypass it.

The official desktop app is still needed for firmware flashing, presets, graphical port and mode assignment, motor tests, blackbox log downloads, full CLI access, restore and detailed verification. This package is independent of Betaflight and M5Stack.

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

## License

[MIT](LICENSE) applies to original Betalight code and artwork. See [third-party notices](THIRD_PARTY.md) for LVGL, font and system library licensing. The package installs notices under `/usr/share/doc/betalight`. Keep the notices when redistributing binaries.

## References

[CardputerZero usage](https://docs.m5stack.com/en/compute/cardputerzero/usage) · [Betaflight safety](https://betaflight.com/docs/wiki/guides/current/Safety) · [MSP implementation](https://github.com/betaflight/betaflight/blob/2026.6.2/src/main/msp/msp.c) · [OSD encoding](https://github.com/betaflight/betaflight/blob/2026.6.2/src/main/osd/osd.h) · [Betaflight app](https://app.betaflight.com/) · [Camera tools](https://www.raspberrypi.com/documentation/accessories/camera-software.html)
