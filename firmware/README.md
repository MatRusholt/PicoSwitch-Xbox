# Building PicoSwitch Xbox 2.1.0-rc.2

Run commands from the repository root. Install Git, Python 3, CMake 3.x, Ninja, a native C/C++ toolchain and Arm GNU Toolchain for bare metal with newlib. Use a short local checkout path on Windows.

```sh
python3 scripts/prepare.py
export PICO_SDK_PATH="$PWD/.deps/sdk"
cmake -S firmware -B build -G Ninja -DPICO_BOARD=pico_w -DCMAKE_BUILD_TYPE=Release
cmake --build build
python3 scripts/verify.py build
```

In PowerShell use `python` and `$env:PICO_SDK_PATH = "$PWD\.deps\sdk"`. Output is `build/PicoSwitchWGA.uf2`. To use prebuilt host tools, add `-DHOST_PIOASM:FILEPATH=<path-to-pioasm>` and `-DHOST_PICOTOOL:FILEPATH=<path-to-picotool>` to the configure step. This was the Windows build path used for RC1, with Arm GCC 7.2.1, CMake 3.31.6 and Raspberry Pi host tools 2.3.1. The compatibility step removes the extra PIO version field produced by newer pioasm for the 1.5.1 SDK.

The preparation script fetches pinned copies of Pico SDK 1.5.1, Bluepad32 4.0.2 and BTstack into `.deps`. The v2 Bluepad32 patch includes the original multi-controller descriptor change, filters Bluetooth discovery by saved addresses or the pairing timer, uses the lwIP polling architecture and keeps a local source path out of diagnostics. The BTstack HIDS fix comes from `Kilde/BTstack.patch`. The remaining v1 patches are historical.

Core 0 services TinyUSB and snapshots. Core 1 polls Bluetooth and lwIP, handles BOOTSEL in RAM with SDK multicore lockout, and stores the player table and preferences in the BTstack flash bank. USB indexed strings 4 and 5 expose only the setup state (open or off) and the current layout. The 2.0 flash record, including the old random key field, stays compatible for rollback. The open AP does not use or disclose that field. The standard eight-byte reports are unchanged. Read-only USB strings 6 and 7 report the radio startup stage and four counters (uptime in ms, current and previous hold times in ms, Wi-Fi seconds remaining). These are available over USB only. The phone page is embedded at build time.

## Temporary access point

The CYW43 driver is asked to limit associations to one. The DHCP server independently grants a single lease per setup session. HTTP and DNS check the lease address and ARP entry. These limits do not authenticate a phone. DNS answers local IPv4 queries with 192.168.4.1 and HTTP probes can trigger a captive portal. HTTPS is never intercepted. Use the numeric HTTP address if the phone does not open a portal.

A POST can only stage a change. The firmware rejects replacement, a request while the button is down and an approval after expiry. It requires a sampled button release after staging, then a short press and release. The LED and page display a pending request for at most 20 seconds. An AP shutdown clears pending state. No web endpoint can confirm, reset or flash the Pico.

## Tests

```sh
cc -std=c11 -Ifirmware/src -Ifirmware/include firmware/src/players.c tests/players.c -o build/players
./build/players
node tests/web.js
python3 tests/usb.py
```

With the Python package `unicorn` and Arm GCC, `python3 tests/arm.py` runs the same C logic tests as Thumb code in emulation. The desktop test uses a hidden Tk window and simulated HID reports. The phone test uses a simulated DOM and network replies. The UF2 verifier compares every block to the linked binary, checks the USB revision and leaves the final 8 KiB for Bluetooth storage.

## Hardware checks still required

- Verify both pads simultaneously, neutral reports on disconnect and reverse-order reconnect after power loss.
- Check that pairing times out and unknown controllers stay out while saved ones can reconnect.
- Check the LED, phone DHCP and portal, live inputs, both layouts, dead zone persistence and Wi-Fi shutdown after three minutes.
- Try another phone during setup. Check that the first retains the only lease and a pending request cannot be replaced. Check timeout and shutdown without a tap.
- Test the physical reset only when willing to clear all pairings and preferences. Confirm default settings and an empty player list.
- Verify independent control on a Switch dock and test radio range inside the printed case.

## Source history

The firmware was adapted from [PicoSwitch WGA at 11a69e9](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/tree/11a69e97161807deb1120d729a62807fefafdfd4). The DHCP server, lwIP options and BOOTSEL routine derive from [Pico examples at eca13ac](https://github.com/raspberrypi/pico-examples/tree/eca13acf57916a0bd5961028314006983894fc84). The DHCP parser includes local length checks and padding handling. See the notices in the source files and the licenses linked from the main README.
