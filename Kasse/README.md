# PicoSwitch • Kasse til Pico W med ben

![Samlet og åben kasse](PicoSwitch.png)

Kassen er 56,2 × 27,4 × 19,2 mm. Der er 10,0 mm fra printkortets underside til kassens indvendige bund. Mål fra selve printpladen til enden af det længste ben, inklusive den sorte plast. Ved op til 9,5 mm er der mindst 0,5 mm luft. Hvis benene er længere, kan højden tilpasses med FREE i design.py.

## Print

| Printer | Projekt | PETG | Estimat |
| --- | --- | ---: | ---: |
| Bambu Lab P2S | [PicoSwitch-P2S.3mf](PicoSwitch-P2S.3mf) | 12,2 g | 48 min |
| Bambu Lab X1E | [PicoSwitch-X1E.3mf](PicoSwitch-X1E.3mf) | 12,5 g | 47 min |

Begge projekter er genåbnet og slicet i Bambu Studio uden advarsler. Vælg den rigtige printer, plade og filamentprofil før print. Der er brugt 0,4 mm dyse, 0,16 mm lag, tre vægge, 20 % gyroid, tekstureret PEI og ingen support. Begge dele bruger samme filament. For to farver som på billedet kan du printe delene hver for sig.

[Bunden](Bund.stl) ligger med åbningen opad, og [låget](Laag.stl) med ydersiden nedad. Behold denne orientering. Den lille fordybning ved bagenden af bunden giver plads til en negl, når låget skal af.

## Samling

1. Tag USB-kablet ud. Sænk kortet ned med benene i de to frie kanaler og mikro-USB-stikket i åbningen. Kontrollér, at kortet hviler på de seks støtter.
2. Vend lågets to huller mod USB-enden. Det store hul giver adgang til BOOTSEL med en stump plastpind. Lysdioden ses gennem det lille hul.
3. Tryk langs begge sider, til de fire clips har fat. Hvis der er modstand, så kontrollér benene og printkanterne før du fortsætter.
4. Kontrollér, at kablet går helt i. Åbningen er 15,4 × 8,4 mm. Prøv begge controllere med låget monteret.
5. Ved åbning løftes låget forsigtigt fra bagenden. Frigør clipsene ét par ad gangen.

## CAD og kontrol

[STEP](PicoSwitch.step) og [FreeCAD](PicoSwitch.FCStd) indeholder to faste dele i samlet position. [design.py](design.py) genererer geometri og STL-filer med FreeCAD 1.1. Kør scriptet med FreeCADs Python i en ny mappe, eventuelt med stien til PicoW.stp som første argument. Ved tilpasning skal 3MF-projekterne laves om med de nye STL-filer.

Grundlaget er Raspberry Pis [Pico W STEP-model og datablad](https://pip.raspberrypi.com/categories/686-raspberry-pi-pico-w). Der er kontrolleret for overlap med alle 24 legemer i modellen, to antagne benrækker, et 14,5 × 7,15 mm kabelhoved og antenneområdet på 14 × 9 mm. Begge STL-filer er hver ét lukket volumen. Der er endnu ikke udført en fysisk prøve af clips, benlængde, USB-kabel eller radiodækning.
