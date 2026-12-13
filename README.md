# PicoSwitch Xbox

Connect two Bluetooth Xbox controllers to one Raspberry Pi Pico W. Each controller gets its own USB gamepad interface for a Nintendo Switch or Switch OLED dock.

![PicoSwitch enclosure with removable lid](Kasse/PicoSwitch.png)

[Printable case](Kasse/README.md) Â· [P2S](Kasse/PicoSwitch-P2S.3mf) Â· [X1E](Kasse/PicoSwitch-X1E.3mf) Â· [STEP](Kasse/PicoSwitch.step) Â· [Build guide](firmware/README.md) Â· [Dansk guide til v1](README-v1-da.md)

## Which firmware should I use?

| Version | Status |
| --- | --- |
| [v1 test UF2](PicoSwitch-Xbox-Pico-W-test.uf2) Â· USB 0101 | Two Xbox controllers produced independent, simultaneous input on Windows on 13 December 2026. The published file replaces a local diagnostic path in the tested build. |
| 2.0.0-rc.1 · USB 0200 | Original WPA2 setup with a password shown in the PC tester. |
| 2.1.0-rc.2 · USB 0211 | Open setup network and physical BOOTSEL confirmation. Verified on four Windows USB interfaces. A phone opened the portal and requested live data. See [release notes](CHANGELOG.md). |

**Switch compatibility is still unverified.** Four USB interfaces appear even with no controllers connected. Two independent button presses are the useful test. Four-player operation has not been tested.

## Install on a Pico W

Use the original **RP2040 Pico W** and a USB data cable. Save a private flash backup with picotool if possible. Backups can contain Bluetooth keys and Wi-Fi credentials.

1. Unplug the Pico. Hold BOOTSEL while connecting USB and release it when the RPI-RP2 drive appears.
2. Copy the chosen UF2 to RPI-RP2. The board restarts. For v2, build from [source](firmware/README.md) or use the matching file from [Releases](https://github.com/MatRusholt/PicoSwitch-Xbox/releases) when available.
3. On the first v2 boot, pairing opens for 90 seconds. Power on the first Xbox pad. Hold its pairing button until the logo flashes quickly, then wait for a steady light and check the buttons. Repeat for the second pad. Ignore Windows Bluetooth pairing prompts.
4. To return to v1, repeat the USB installation with the v1 file. Changing firmware can leave saved settings in flash.

## Set up 2.1 from a phone

1. With the Pico running, hold **BOOTSEL for 3 seconds**. **Release as soon as the LED turns solid.** Setup begins on release. Wi-Fi is off at boot. Do not keep holding the button while looking for the network. A 10-second hold resets RC2 and clears pairings.
2. On your phone, connect to **PicoSwitch Setup** without a password. Stay connected when the phone reports no internet. If the network sign-in page does not appear, open [http://192.168.4.1](http://192.168.4.1).
3. Review live buttons and sticks. Battery estimates appear only when reported. Brief taps can fall between screen refreshes.
4. Choose a layout and stick dead zone, then tap **Request settings change**. To start or stop controller pairing, use **Pair 90 s** or **Close** instead.
5. Check the yellow prompt for the exact change. **Briefly press and release BOOTSEL within 20 seconds** to approve it. The LED flashes twice repeatedly while waiting. Ignore unexpected prompts. Only one request can wait at a time.
6. Hold BOOTSEL for 3 seconds again to stop Wi-Fi. It also stops automatically after three minutes, even if a phone is connected. Turning Wi-Fi off discards unconfirmed changes.

**Privacy** · This temporary network and its HTTP page are unencrypted. Nearby people could observe or modify traffic or connect before you. Open it only in a trusted location, avoid entering sensitive inputs while it is active and turn it off before playing. The Pico reserves one phone lease per session. If the wrong phone connects first, toggle setup off and back on. There is no internet forwarding, web reset or web firmware upload.

## BOOTSEL after startup

| Hold time | Wi-Fi off | Wi-Fi on |
| --- | --- | --- |
| About half a second | Open pairing for 90 seconds | Approve the pending change, otherwise do nothing |
| 3 seconds | Start setup | End setup |
| 10 seconds, until the LED flashes very fast | Clear remembered players, Bluetooth keys and settings and restart | Same reset |

Fast regular blinking means pairing is open. Wi-Fi can still be active during this time. An almost solid light indicates Wi-Fi setup. Confirmation takes priority over pairing, which takes priority over Wi-Fi. In play mode the LED gives one pulse per connected pad every three seconds, or one brief flicker while waiting.

The Pico remembers the first available USB slot for each controller address. Turn known controllers on in either order. The console can still assign its own player numbers. Devices that change Bluetooth address may need pairing again. All four saved slots remain reserved until reset.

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

Connect the Pico to USB on the dock. Enable *System Settings â†’ Controllers and Sensors â†’ Pro Controller Wired Communication*. Open *Controllers â†’ Change Grip/Order*. Try LB + RB on each pad in turn. Confirm that two players appear and that each can move independently in a local multiplayer game.

## Credits and notices

Derived from [PicoSwitch WGA](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/tree/11a69e97161807deb1120d729a62807fefafdfd4) with [Bluepad32](https://github.com/ricardoquesada/bluepad32/tree/d69cfcb59aad3836e07ba024b4b75c5a7a095d9c), BTstack, TinyUSB, lwIP and the Raspberry Pi Pico SDK. See [upstream issue 14](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/issues/14). For personal, non-commercial use. See [third-party notices](Kilde/Licenser.txt), [lwIP](firmware/LICENSE-lwip.txt), [Pico examples](firmware/LICENSE-examples.txt) and [firmware license](firmware/LICENSE).
