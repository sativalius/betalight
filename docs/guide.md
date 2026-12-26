# Betalight guide

[Back to Betalight](../README.md)

## Connecting a flight controller

Remove the propellers, disconnect the flight battery and turn the ARM switch off. Keep the switch off until you disconnect. Power the flight controller over USB and close other configurators.

Set the CardputerZero USB switch to Host. Connect the controller's USB port to USB-A or USB-C1 with a data cable. Use A/D to select the port and OK to connect. Betalight scans ttyACM and ttyUSB devices and uses MSP v1 at 115200 baud. Press R to reconnect. A lost connection clears pending edits.

Back up the configuration before editing. If a write fails or the connection drops, power cycle the controller and verify all profiles, settings and arming status in the official app. Do not bypass an arming block.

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

## Rates and PID tuning

Edit the current rate model, roll/pitch/yaw limits, expo, throttle parameters and basic P/I/D gains. Switch the active rate and PID profiles under More. The graph shows positive stick travel and angular velocity in degrees per second. Quick uses the default expo algorithm as an approximation. Changing the rate model itself is an expert setting. The app does not convert values between models.

## Calibration

The yellow end of the quad points forward. The tail has red markers. The attitude display uses FC roll, pitch and yaw before and during calibration. R recenters the view without changing the FC. Readouts stay in FC coordinates. Yaw can drift without a heading reference. Accelerometer calibration requires a level, stationary drone. For compass calibration, start rotating immediately on all axes. The timer allows for the firmware's movement detection period. An acknowledged request and expired timer do not establish calibration quality. Verify the readings after calibration. ACC trim is a separate editor.

## OSD editor

The grid uses the FC canvas size. F/X selects an item, A/D skips five, P cycles the profile being edited and Space toggles visibility. OK picks up the item and makes it visible. Use WASD to move, OK to place, ESC to cancel the move. B reviews changes and Y saves. Position is shared across OSD profiles. Visibility is per profile. V opens a full-screen preview with only visible elements. V or ESC returns to editing. An amber item marks the edit selection even when hidden. The editor draws its own glyphs at the positions reported by the FC, including a moving horizon, crosshair, sidebars, stick overlays and compass tape. It uses USB telemetry for values such as voltage, current, throttle, GPS and attitude. A dash or a name followed by dashes marks unavailable data. Timers, warning text, digital link quality and some vendor-specific items cannot be reproduced from standard USB telemetry. Unit conversions, font widths, receiver scaling and horizon limits can differ from the actual OSD. Verify the layout in your goggles.

Press **C** while selecting or moving an item to toggle the Cardputer's camera behind the OSD. The preview rotates the local camera image 180 degrees to match the CardputerZero sensor mounting. The OSD and saved layout stay in their original orientation. No video is saved, transmitted, or obtained from the drone. The optional camera feature needs a working `/usr/bin/rpicam-vid` or `/usr/bin/libcamera-vid` with YUV420 output. If missing, install the camera tools for your OS image (typically `rpicam-apps` on Raspberry Pi OS). The grid remains available when the camera is absent or busy. Allow up to 15 seconds for startup. Close other camera apps and press C again to retry.

## Live data

Read receiver bars, attitude, battery, arming blocks, raw sensors, GPS, mode ranges, motor output values, filters, failsafe, VTX and flash usage. Some screens require firmware features or attached sensors. No motor commands are sent.

## More

Profiles, deadband, ACC trim, expert settings, backup and controls. Expert mode uses Betaflight's interactive CLI to fetch `get`. Search for e.g. `gyro`, `vtx`, `osd`, `failsafe`, `blackbox` or `battery`. Simple numeric ranges and supported choice lists are editable. Strings, arrays and unknown formats are read-only. Firmware limits alone cannot guarantee a safe configuration. Only edit settings you understand. The FC reboots on CLI exit or save. Reconnect and verify saved values after reboot.

**Create backup** exports the FC's `diff all` text under `$HOME/Betalight` for the launcher account (often `/root/Betalight`). It can contain device identifiers and personal settings. Keep it private. This is a configuration difference file, not a firmware image. Review it in the official app before using it on matching hardware and firmware.

## Compatibility

Betalight checks for MSP API 1.46–1.49 and a disarmed controller. It requests an arming block before calibration, CLI access or writes. For MSP edits, Betalight checks the original data and profiles and reads settings back before and after the EEPROM command. Verify persistence after a power cycle.

Use the [official app](https://app.betaflight.com/) for flashing, presets, graphical port and mode assignment, motor tests, blackbox downloads and restores.
