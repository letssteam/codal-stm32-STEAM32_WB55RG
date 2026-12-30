# codal-stm32-STEAM32_WB55RG

[![build](https://github.com/steamicc/codal-stm32-STEAM32_WB55RG/actions/workflows/build.yml/badge.svg)](https://github.com/steamicc/codal-stm32-STEAM32_WB55RG/actions/workflows/build.yml)

[CODAL](https://github.com/lancaster-university/codal) target of the
[STeaMi](https://www.steami.cc/) board. CODAL (Component Oriented Device Abstraction Layer) is the
C++ runtime developed by Lancaster University and used by Microsoft MakeCode.

This repository describes the board to CODAL: its pins, its buses and its build settings. It
contains no driver.

`steami.init()` draws the eyes of the STeaMi on the display, as MicroPython and Arduino do: a program that does
not use the display never leaves on it what the last one drew. It takes about 0.35 s on a V1c. To keep the
display as it is, set `"STEAMI_BOOT_EYES": 0` in the `config` of `codal.json`.

The CODAL support of the board is being resumed (December 2026). The maintained ways to program the
board are MicroPython and Arduino: see the [STeaMi wiki](https://wiki.steami.cc).

## Where things are

| Repository | Content |
| --- | --- |
| This one | Model of the board, build settings, debug scripts |
| [steamicc/codal-steami](https://github.com/steamicc/codal-steami) | Development environment: clone, build, flash and debug everything |
| [steamicc/codal-steami-samples](https://github.com/steamicc/codal-steami-samples) | Sample programs |
| [letssteam/codal-stm32](https://github.com/letssteam/codal-stm32) | STM32 layer |
| [steamicc/arduino-steami-lib](https://github.com/steamicc/arduino-steami-lib) | Drivers and `Steami` object, shared with Arduino |
| [letssteam/codal-core](https://github.com/letssteam/codal-core) | CODAL runtime |
| [letssteam/codal](https://github.com/letssteam/codal) | Build system |

What is specific to the STeaMi is in the `steamicc` organisation; the layers shared with other
boards are in `letssteam`.

In this repository:

- `model/`: the `STeaMi` class (timer, message bus, serial port, I2C and SPI buses) and the
  `STeaMiIO` class (pins), and the eyes shown at start-up (`STeaMiEyes`);
- `target.json`: processor, compiler flags and CODAL settings;
- `target-locked.json`: the same, with the exact versions of the libraries, for a `codal.json` without
  `"dev": true`;
- `samples/main.cpp`: the default application (Blink), used when there is no other;
- `scripts/`: OpenOCD configuration and SVD file, used by the debugger.

## Build and flash

Docker is the only tool needed. From the development environment:

```bash
git clone https://github.com/steamicc/codal-steami.git
cd codal-steami
docker run --rm --user "$(id -u):$(id -g)" -e HOME=/tmp -v "$PWD":/work -w /work \
    letssteam/makecode-toolchain:latest make setup build_codal-stm32-STEAM32_WB55RG
```

This builds the Blink. To build a sample, use the target `build_codal-steami-samples` with
`SAMPLE=LEDS_BOUTONS_SAMPLE`; the [README of codal-steami](https://github.com/steamicc/codal-steami#readme)
gives the other commands and the VS Code setup.

To flash the board, copy `codal/STM32.hex` to the `STeaMi` USB volume.

## Use the model

```cpp
#include "STeaMi.h"

codal::STeaMi steami;

auto main() -> int
{
    steami.init();

    while (true) {
        steami.io.ledRed.setDigitalValue(1);
        steami.sleep(500);
        steami.io.ledRed.setDigitalValue(0);
        steami.sleep(500);
    }
}
```

| Member | Use |
| --- | --- |
| `steami.serial` | Serial port of the USB connector, through the interface chip |
| `steami.i2cInt` | I2C bus of the sensors on the board |
| `steami.i2cExt` | I2C bus of the edge connector (P19, P20) and of the Qwiic connector |
| `steami.spiInt` | SPI bus of the display |
| `steami.spiExt` | SPI bus of the edge connector (P13, P14, P15) |
| `steami.io` | Pins: `p0` to `p16`, `p19`, `p20`, LEDs, buttons A, B and Menu, speaker, microphone… |

`steami.i2cInt` starts at 100 kHz, and `steami.i2cExt` at 400 kHz. At 400 kHz, more transfers of
`steami.i2cInt` fail on a board without a battery: its gauge starts again about twice a second. Do not go to
1 MHz there: the APDS-9960 of the V1a and V1b does not work at that speed. For a slower module on the edge
connector, call `steami.i2cExt.setFrequency(100'000)`.

The drivers are in [arduino-steami-lib](https://github.com/steamicc/arduino-steami-lib/blob/main/codal/README.md),
shared with Arduino. Its `Steami` object finds the revision of the board, and gives each quantity from
the right chip: the same program runs on a V1a, a V1b and a V1c.

The board variant defines the macros `P0` to `P20`: do not use these names for anything else.

## Hardware support

The V1c is the deployed revision of the board. The sensors and the display are not the same on V1a
and V1b.

| Component | Board | Class in `arduino-steami-lib` | Sample |
| --- | --- | --- | --- |
| RGB LED | all | `SteamiLed` | `CLIGNOTER_LED_SAMPLE` |
| Buttons A, B and Menu, D-pad (MCP23009E expander) | all | `SteamiButtons`, `SteamiPad` | `LEDS_BOUTONS_SAMPLE` |
| Distance (VL53L1X) | all | `SteamiDistance` | `DISTANCE_MESURE_SAMPLE` |
| Motion (ISM330DL) | all | `SteamiAccelerometer`, `SteamiGyroscope` | `ACCUEIL_SAMPLE` |
| Magnetometer (LIS2MDL) | all | `SteamiMagnetometer`, `SteamiCompass` | `ACCUEIL_SAMPLE` |
| Battery gauge (BQ27441) | all | `SteamiBattery` | `BATTERIE_NIVEAU_SAMPLE` |
| Microphone (IMP34DT05) | all | `SteamiMicrophone` | `MICROPHONE_NIVEAU_SAMPLE` |
| Files on the USB volume (flash memory of the interface chip) | all | `SteamiUsbFile` | `STOCKAGE_USB_SAMPLE` |
| Temperature, humidity, pressure | V1c: BME280; V1a, V1b: WSEN-HIDS and WSEN-PADS | `SteamiTemperature`, `SteamiHumidity`, `SteamiPressure` | `METEO_SAMPLE` |
| Light, colour, gesture (APDS-9960) | V1a, V1b | `SteamiLight`, `SteamiColor`, `SteamiGesture` | `LUMIERE_COULEUR_SAMPLE` |
| Display | V1c: GC9A01, round, in colour; V1a, V1b: SSD1327, grey | `SteamiScreen`, `SteamiDisplay` | `PREMIER_PROGRAMME_SAMPLE` |

Two parts come from the CODAL libraries:

| Component | Board | Library | Sample |
| --- | --- | --- | --- |
| Bluetooth Low Energy | all | [codal-stm32](https://github.com/letssteam/codal-stm32) | `BLE_ANNONCE_SAMPLE` |
| Jacdac connector | all | [codal-jacdac](https://github.com/letssteam/codal-jacdac) | `JACDAC_MODULES_SAMPLE` |

The Bluetooth sample builds, but has not been checked on a V1c yet.

The model stays the same on every revision:

- it has only the pins of the STM32WB55. Those of the expander, P24, P25, P28, P29 and the four directions of the
  D-pad, are read with `SteamiPad` and `SteamiButtons`;
- it does not give the revision of the board: `Steami.releaseName()` does.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[GPL-3.0-or-later](LICENSE), with an [additional permission](LICENSE-EXCEPTION.md) to link with the
software of STMicroelectronics under SLA0044 (Bluetooth and USB).

The code published before this change was under the MIT license: its notice stays in [LICENSES/MIT.txt](LICENSES/MIT.txt).
