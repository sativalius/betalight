# Application Store Publish Record

Keep this file in the application project root. Update it when package
metadata, listing copy, assets, privacy choices, or submission status changes.

Portal: <https://dev.cardputer.cc/#/upload>

## Package

- Debian package path: `dist/betalight_0.2.0_arm64.deb`
- Package: `betalight`
- Version: `0.2.0`
- Architecture: `arm64`
- Maintainer: sativalius <168334633+sativalius@users.noreply.github.com>
- APPLaunch desktop path: `/usr/share/APPLaunch/applications/betalight.desktop`
- Executable path: `/usr/share/APPLaunch/bin/betalight`

## Source and Ownership

- Public source repository: https://github.com/sativalius/betalight
- Expected GitHub uploader/owner: sativalius
- Hide uploader email: `true`

## Listing

- Application name: Betalight
- One-line summary (maximum 80 characters): Tune Betaflight rates, calibrate sensors and edit OSD layouts over USB.
- Description: Independent offline configurator with a live 3D attitude display, rate curves, PID controls, a camera-assisted OSD layout editor, live data, configuration backups and searchable expert settings. Remove props before connecting a drone. Bench validation of persistent writes is pending.
- Categories (maximum 6): Hardware & IoT

- Proposed share code: BLFP
- Original code license: MIT. See THIRD_PARTY.md for dependencies.
- Permissions: optional local camera and external USB flight controller. No microphone, local IMU, networking, background service or external display.
- Canonical store fields: `app-builder.json`.

## Assets

- 256 x 256 source icon: `applaunch/share/images/betalight.png`
- Icon packaged in `.deb`: `/usr/share/APPLaunch/share/images/betalight.png`
- Screenshot 1 (320 x 170): `screenshots/home.png`
- Screenshot 2 (320 x 170): `screenshots/orientation.png`
- Screenshot 3 (320 x 170): `screenshots/rates.png`
- Screenshot 4 (320 x 170): `screenshots/osd.png`
- Demo video: `dist/betalight-demo.mp4` (on-device rendering with simulated input). Confirm whether physical footage is needed before store submission.

## Preflight

- [x] `.deb` exists and can be parsed.
- [x] Control fields contain Package, Version, Architecture, and Maintainer.
- [x] Architecture is appropriate for the package (`arm64` for native binaries).
- [x] APPLaunch `.desktop`, executable, and PNG icon exist inside the package.
- [ ] Package name ownership and update version are valid.
- [x] Listing copy and categories have been reviewed.
- [x] Four clean 320 x 170 baseline screenshots exist.
- [x] No credentials, tokens, or private server details are embedded.
- [ ] Store submission approved separately from GitHub publication.

## Submission Result

- Status: `not submitted`
- GitHub prerelease: https://github.com/sativalius/betalight/releases/tag/v0.2.0
