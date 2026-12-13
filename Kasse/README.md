# Pico W case for boards with two rows of pins

![Assembled case and open base](PicoSwitch.png)

[Dansk vejledning](README-da.md)

The enclosure measures **56.2 × 27.4 × 19.2 mm**. There is 10 mm between the underside of the PCB and the floor. Measure from the board to the longest pin tip, including the plastic spacer. Pins up to 9.5 mm leave at least 0.5 mm clearance. For longer pins adjust `FREE` in [design.py](design.py).

## Printing

| Printer | Project | PETG | Estimate |
| --- | --- | ---: | ---: |
| Bambu Lab P2S | [PicoSwitch-P2S.3mf](PicoSwitch-P2S.3mf) | 12.2 g | 48 min |
| Bambu Lab X1E | [PicoSwitch-X1E.3mf](PicoSwitch-X1E.3mf) | 12.5 g | 47 min |

Both projects were reopened and sliced in Bambu Studio without warnings. Check the printer, build plate and material profile before printing. The projects use a 0.4 mm nozzle, 0.16 mm layers, three walls, 20% gyroid, textured PEI and no supports.

Print the [base](Bund.stl) opening up and the [lid](Laag.stl) outside face down. Both parts use one filament. Print them separately for two colours.

## Assembly

1. Unplug USB. Lower the board into the base with the pins in the channels and the micro-USB port in the opening. Check that the board sits on all six supports.
2. Orient the lid with both holes towards USB. The large opening gives access to BOOTSEL with a blunt plastic tool. The small hole exposes the status LED.
3. Press along both sides until all four clips engage. If there is resistance, check pin clearance and print edges.
4. Check that the cable plugs in fully through the 15.4 × 8.4 mm opening. Test both pads with the lid installed.
5. To reopen, lift the lid at the rear notch and release one pair of clips at a time.

## CAD and checks

The [STEP](PicoSwitch.step) and [FreeCAD](PicoSwitch.FCStd) models contain two solid parts in assembled position. Run `design.py` with FreeCAD 1.1 Python in a new directory to generate geometry and STL files. Optionally supply the path to PicoW.stp as the first argument. Rebuild the 3MF projects after changing the geometry.

The design uses [Raspberry Pi’s Pico W model and datasheet](https://pip.raspberrypi.com/categories/686-raspberry-pi-pico-w). Digital checks covered all 24 board solids, two assumed pin rows, a 14.5 × 7.15 mm cable head and a 14 × 9 mm antenna area. Each STL is a single closed volume. Clip fit, pin clearance, cable fit and radio range still need a physical test.
