# Betalight

Tune Betaflight on your CardputerZero. Adjust rates and PIDs, check orientation in 3D and edit your OSD over USB.

![Home](screenshots/home.png) ![3D orientation](screenshots/orientation.png)
![Rates](screenshots/rates.png) ![OSD editor](screenshots/osd.png)

## Quick start

Download the [ARM64 beta](https://github.com/sativalius/betalight/releases/tag/v0.2.1) and install it on the CardputerZero.

```sh
sudo apt install ./betalight_0.2.1_arm64.deb
```

Open **Betalight** and press **M** to try the demo. Press **2** for the OSD editor, **C** for the local camera and **V** for full screen. Hold **Esc** to quit.

## Connecting your drone

**Remove the propellers, disconnect the flight battery and switch ARM off.** Set the CardputerZero to USB Host, plug the flight controller into USB-A or USB-C1 and press **OK**.

Supports Betaflight MSP 1.46–1.49. Back up your settings first. Hardware write persistence is still unverified. Check your changes in the [official app](https://app.betaflight.com/) after a power cycle and before flight.

[User guide](docs/guide.md) · [Build and test](docs/build.md) · [MIT license](LICENSE) · [Third-party notices](THIRD_PARTY.md)

Independent project, unaffiliated with Betaflight or M5Stack.
