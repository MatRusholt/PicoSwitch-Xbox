# PicoSwitch Xbox

To trådløse Xbox-controllere på én Raspberry Pi Pico W med USB til Nintendo Switch.

![PicoSwitch med kliklåg](Kasse/PicoSwitch.png)

[Print kassen til Pico W med ben](Kasse/README.md) · [P2S](Kasse/PicoSwitch-P2S.3mf) · [X1E](Kasse/PicoSwitch-X1E.3mf) · [STEP](Kasse/PicoSwitch.step)

## Status

Den 13. december 2026 blev to Xbox-controllere testet via samme Pico W på Windows. Original firmware gav knaptryk på én USB-indgang. Den ændrede version gav samtidige uafhængige tryk på USB 1 og 2. Test på Nintendo Switch samt fysisk pasform af kassen afventer.

## PC-test

Brug Python 3 med Tk og installér afhængigheden med `python -m pip install -r requirements.txt`. Åbn derefter **Start PC-test.cmd** på Windows. Testen læser kun PicoSwitch-enheden med VID 0F0D og PID 0092.

1. Sæt Picoen i pc’en med et USB-datakabel. Lad BOOTSEL være sluppet ved normal brug.
2. Tænd den første controller, og hold parringsknappen ved USB-stikket inde, til Xbox-logoet blinker hurtigt. Vent, til det lyser konstant. Tryk A og se, hvilken USB-indgang der reagerer.
3. Lad den første være tændt. Gentag med den anden og tryk B. Spring Windows’ tilbud om Bluetooth-parring over.
4. Hold A på den første og B på den anden samtidig i tre sekunder. To forskellige USB-indgange skal vise hver sit tryk. Slip én ad gangen og kontroller, at den anden fortsat reagerer.
5. Gentag efter at have taget Picoens USB-kabel ud og sat det i igen. Ved ændret parringsrækkefølge kan indgangene skifte plads.

Fire USB-indgange kan ses uden tilsluttede controllere. Testen får ikke Bluetooth-adresser eller status på selve parringen. Den viser de knapper, som Picoen sender til pc’en.

## Testfirmware

**PicoSwitch-Xbox-Pico-W-test.uf2** er kun til Raspberry Pi Pico W med RP2040. Kontrollér korttypen først. Gem om muligt den oprindelige firmware med picotool før udskiftning. Ved installation holdes BOOTSEL inde, mens USB tilsluttes. Slip, når RPI-RP2 vises, og kopiér UF2-filen til drevet. Picoen genstarter. Den nye USB-revision er 0101. Filen er en testversion. Gentag PC-testen efter installation.

## Switch og Switch OLED

Tilslut Picoen til USB på docken. Aktivér *System Settings → Controllers and Sensors → Pro Controller Wired Communication*. Gå til *Controllers → Change Grip/Order*. Prøv LB + RB på hver Xbox-controller efter tur. Kontrollér, at der kommer to spillere, og test i et lokalt spil for to. Knapperne følger Nintendo-placeringen, så Xbox B svarer til Nintendo A.

## Kilde og bygning

Grundlaget er [PicoSwitch](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/tree/11a69e97161807deb1120d729a62807fefafdfd4) med Bluepad32 4.0.2 (d69cfcb), BTstack 1808b31 og Pico SDK 1.5.1. Se også [fejlrapport 14](https://github.com/juan518munoz/PicoSwitch-WirelessGamepadAdapter/issues/14). Til privat brug. Se Kilde/Licenser.txt.

PicoSwitch.patch hæver Bluetooth-grænserne, gemmer parringer mellem opstarter og deler USB-data op pr. spiller. Bluepad32.patch giver mere samlet plads til BLE-enhedernes HID-beskrivelser. BTstack.patch er Bluepad32s medfølgende rettelse 0001 til HIDS. Anvend hver patch med git apply i roden af det tilsvarende projekt efter initialisering af submodulerne. Brug en separat Pico SDK 1.5.1 med submoduler og PICO_SDK_PATH sat. Byg med cmake -S . -B build -DPICO_BOARD=pico_w og cmake --build build.

GitHub-filen har samme programkode som den PC-testede version. Kun en lokal mappesti i en diagnostiktekst er anonymiseret. Den ændrede fil er sammenlignet med originalen på byte-niveau og er ikke separat flashet.

SHA-256 for UF2-filen i dette repository er 6B93607034CAC5983322D07D34304B12D5993AEDA01D3726A0C9DF9E47043520.
