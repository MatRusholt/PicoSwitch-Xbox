# PicoSwitch Xbox

Connect two Bluetooth Xbox controllers to one Raspberry Pi Pico W. Each controller gets its own USB gamepad interface for a Nintendo Switch or Switch OLED dock.

![PicoSwitch enclosure with removable lid](Kasse/PicoSwitch.png)

[Printable case](Kasse/README.md) · [P2S](Kasse/PicoSwitch-P2S.3mf) · [X1E](Kasse/PicoSwitch-X1E.3mf) · [STEP](Kasse/PicoSwitch.step) · [Build guide](firmware/README.md) · [Dansk guide til v1](README-v1-da.md)

## Which firmware should I use?

| Version | Status |
| --- | --- |
| [v1 test UF2](PicoSwitch-Xbox-Pico-W-test.uf2) · USB 0101 | Two Xbox controllers produced independent, simultaneous input on Windows on 13 December 2026. The published file replaces a local diagnostic path in the tested build. |
| 2.0.0-rc.1 · USB 0200 | Development build with remembered slots, LED status, a pairing window and mobile setup. Software checks passed. Physical validation is pending. See [release notes](CHANGELOG.md). |

**Switch compatibility is still unverified for both builds.** Four USB interfaces appear even with no controllers connected. Two independent button presses are the useful test. Four-player operation has not been tested.

## Install on a Pico W

Use the original **RP2040 Pico W** and a USB data cable. Save a private flash backup with picotool if possible. Backups can contain Bluetooth keys and Wi-Fi credentials.

1. Unplug the Pico. Hold BOOTSEL while connecting USB and release it when the RPI-RP2 drive appears.
2. Copy the chosen UF2 to RPI-RP2. The board restarts. For v2, build from [source](firmware/README.md) or use the matching file from [Releases](https://github.com/MatRusholt/PicoSwitch-Xbox/releases) when available.
3. On the first v2 boot, pairing opens for 90 seconds. Power on the first Xbox pad. Hold its pairing button until the logo flashes quickly, then wait for a steady light and check the buttons. Repeat for the second pad. Ignore Windows Bluetooth pairing prompts.
4. To return to v1, repeat the USB installation with the v1 file. Changing firmware can leave saved settings in flash.

## Controls in v2

Press BOOTSEL **after** the Pico has started. Actions happen on release.

| Hold time | Action |
| --- | --- |
| About half a second | Open pairing for 90 seconds |
| 3 seconds | Toggle the local setup network for up to 5 minutes |
| 10 seconds, until the LED flashes very fast | Clear remembered players, Bluetooth keys, settings and Wi-Fi password, then restart |

Fast regular blinking means pairing is open. An almost solid light indicates Wi-Fi setup. Pairing takes priority over Wi-Fi. In play mode the LED gives one pulse per connected pad every three seconds, or one brief flicker while waiting.

The Pico remembers the first available USB slot for each controller address. Turn known controllers on in either order. The console can still assign its own player numbers. Devices that change Bluetooth address may need pairing again. All four saved slots remain reserved until reset.

## Mobile setup in v2

1. Connect the Pico to your PC and start the USB test below. Hold BOOTSEL for 3 seconds and release.
2. Select **Show Wi-Fi key**. Join **PicoSwitch** on your phone using the displayed password. Stay connected when the phone reports no internet.
3. Go to [http://192.168.4.1](http://192.168.4.1). Check USB output buttons and sticks, open or close pairing and save the layout and dead zone for all players. Battery estimates appear only when reported. Brief taps can fall between screen refreshes.
4. Hold BOOTSEL for 3 seconds again to end setup before playing. Wi-Fi starts off at power-up.

The Pico creates a local WPA2 network with a generated password. Anyone with the key nearby can read live input and change settings while setup is active. Only use trusted USB hosts. A factory reset changes the key.

| Layout | Xbox A | Xbox B | Xbox X | Xbox Y |
| --- | --- | --- | --- | --- |
| Nintendo positions, default | B | A | Y | X |
| Match Xbox letters | A | B | X | Y |

## Test two controllers on Windows

Install Python 3 with Tk. From the project folder run `python -m pip install -r requirements.txt` and open **Start PC-test.cmd**. The launcher also supports a local `.venv` with the same dependency.

* Hold A on one controller and B on the other for three seconds. Look for activity on **two different rows**. Release one at a time and check the other still responds.
* Unplug the Pico, reconnect and turn the pads on in reverse order. On v2 each should return to its previous USB row.
* The app filters for PICOSWITCH CONTROLLER, VID 0F0D and PID 0092. It shows Xbox button names when the layout is known. A steady logo alone does not establish which device the pad is controlling.

## Test on Switch or Switch OLED

Connect the Pico to USB on the dock. Enable *System Settings → Controllers and Sensors → Pro Controller Wired Communication*. Open *Controllers → Change Grip/Order*. Try LB + RB on each pad in turn. Confirm that two players appear and that each can move independently in a local multiplayer game.

## Credits and notices

Derived from [PicoSwitch WGA](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/tree/11a69e97161807deb1120d729a62807fefafdfd4) with [Bluepad32](https://github.com/ricardoquesada/bluepad32/tree/d69cfcb59aad3836e07ba024b4b75c5a7a095d9c), BTstack, TinyUSB, lwIP and the Raspberry Pi Pico SDK. See [upstream issue 14](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/issues/14). For personal, non-commercial use. See [third-party notices](Kilde/Licenser.txt), [lwIP](firmware/LICENSE-lwip.txt), [Pico examples](firmware/LICENSE-examples.txt) and [firmware license](firmware/LICENSE).
