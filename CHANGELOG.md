# PicoSwitch Xbox changes

## 2.1.0-rc.2 · Wi-Fi diagnostics

RP2040 Pico W, USB revision 0211. Adds read-only USB indicators for startup stages and BOOTSEL timing. Verified an open PicoSwitch Setup network, captive portal, page delivery, live status requests and USB button input from one controller during setup. Two-player and Switch tests are pending for this build.

With USB connected, hold BOOTSEL for 3 seconds and **release when the LED turns solid**. Connect on your phone without a password. If necessary, open http://192.168.4.1. Review the change and tap BOOTSEL once within 20 seconds to approve. Anyone nearby can observe unencrypted traffic. Wi-Fi stops after 3 minutes.

**Do not keep holding BOOTSEL while looking for Wi-Fi.** A hold of 10 seconds or longer resets this build when released, clearing pairings and preferences.

## 2.1.0-rc.1 · Open setup with physical confirmation

RP2040 Pico W only. USB revision 0210. Boot and four USB interfaces verified on Windows after flashing.

* Hold BOOTSEL for 3 seconds to enable **PicoSwitch Setup** for up to 3 minutes. No password or PC app needed. Use http://192.168.4.1 if the portal does not open automatically.
* Check the exact settings or pairing request on your phone. Confirm with a short BOOTSEL press within 20 seconds. A double flash indicates a pending change. Ignore it to let it expire.
* Wi-Fi starts off. One phone lease is available per session. The network is unencrypted, so use setup in a trusted location. Anyone nearby can potentially see inputs.
* Existing 2.0 controller slots and settings are retained. The USB tester now labels its optional connection guide **Wi-Fi setup**.

Software checks cover the physical confirmation logic, timeouts, phone UI, DNS and USB tester. Switch and two-player hardware validation are pending for this build.

## 2.0.0-rc.1 · Hardware test pending

RP2040 Pico W only. USB revision 0200.

* Save up to four controller addresses and reserve each USB slot across reconnects.
* Open pairing for 90 seconds on first use or on a short BOOTSEL press. Count connected pads with the onboard LED.
* Hold BOOTSEL for three seconds to enable a five-minute local setup network. Show the generated key in the Windows USB tester.
* View buttons, sticks and reported battery levels from a phone. Choose Nintendo positions or matching Xbox letters and adjust the dead zone.
* Hold BOOTSEL for ten seconds and release to erase saved controllers, Bluetooth keys and preferences.

The firmware builds and passes software checks. Physical Bluetooth, Wi-Fi, BOOTSEL and console tests are pending. Keep the v1 UF2 available for rollback.

## v1 test · USB 0101

Two independent Xbox pads verified on Windows with the multi-BLE changes. The published v1 file differs only in a diagnostic path. SHA-256 `6b93607034cac5983322d07d34304b12d5993aeda01d3726a0c9df9e47043520`.
