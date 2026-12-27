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
| [letssteam/codal-stm32](https://github.com/letssteam/codal-stm32) | STM32 layer and drivers of the sensors |
| [letssteam/codal-core](https://github.com/letssteam/codal-core) | CODAL runtime |
| [letssteam/codal](https://github.com/letssteam/codal) | Build system |

What is specific to the STeaMi is in the `steamicc` organisation; the layers shared with other
boards are in `letssteam`.

In this repository:

- `model/`: the `STeaMi` class (timer, message bus, serial port, I2C and SPI buses) and the
  `STeaMiIO` class (pins), and the eyes shown at start-up (`STeaMiEyes`);
- `target.json`: processor, compiler flags and CODAL settings;
- `target-locked.json`: the same, with the exact versions of the libraries;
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

Drivers are created by the application, on one of these buses.

The board variant defines the macros `P0` to `P20`: do not use these names for anything else.

## Hardware support

The V1c is the deployed revision of the board. The sensors and the display are not the same on V1a
and V1b.

| Component | Board | Driver in `codal-stm32` | Sample |
| --- | --- | --- | --- |
| LEDs, buttons A, B and Menu | all | pins of the model | `CLIGNOTER_LED_SAMPLE`, `LEDS_BOUTONS_SAMPLE` |
| D-pad (MCP23009E expander) | all | `MCP23009-E` | `COMPOSANTS_SAMPLE` |
| Distance (VL53L1X) | all | `VL53L1X` | `DRIVER_VL53L1X_SAMPLE` |
| Motion (ISM330DL) | all | `ISM330DL` | `COMPOSANTS_SAMPLE` |
| Magnetometer (LIS2MDL) | all | `LIS2MDL` | `COMPOSANTS_SAMPLE` |
| Battery gauge (BQ27441) | all | `BQ27441` | `DRIVER_BQ27441_SAMPLE` |
| Microphone | all | `STM32SAI` | `DRIVER_IMP34DT05_SAMPLE` |
| Flash memory of the interface chip | all | `daplink_flash` | `DRIVER_DAPLINK_FLASH_SAMPLE` |
| Bluetooth Low Energy | all | `Bluetooth` | `BLE_ANNONCE_SAMPLE` |
| Temperature, humidity, pressure (BME280) | V1c | `BME280` | `DRIVER_BME280_SAMPLE` |
| Round display (GC9A01) | V1c | none yet | |
| Humidity, temperature (WSEN-HIDS) | V1a, V1b | `HTS221` | `COMPOSANTS_SAMPLE` |
| Pressure (WSEN-PADS) | V1a, V1b | `WSEN-PADS` | `DRIVER_WSEN_SAMPLE` |
| Light, colour, gesture (APDS-9960) | V1a, V1b | `APDS9960` | `DRIVER_APDS9960_SAMPLE` |
| Display (SSD1327) | V1a, V1b | `SSD1327` | `DRIVER_SSD1327_SAMPLE` |
| Jacdac connector | all | in progress ([codal-stm32#118](https://github.com/letssteam/codal-stm32/pull/118)) | |

A driver in this table exists and builds. It does not mean that it has been checked on the V1c:
most of the samples were written for the first revisions.

Known limits of the model:

- the pins of the expander (`p24`, `p25`, `p28`, `p29` and the four directions of the D-pad) are
  declared but do not work as pins: use the `MCP23009-E` driver
  ([#22](https://github.com/steamicc/codal-stm32-STEAM32_WB55RG/issues/22));
- the model does not know the revision of the board (same issue).

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

[GPL-3.0-or-later](LICENSE), with an [additional permission](LICENSE-EXCEPTION.md) to link with the
software of STMicroelectronics under SLA0044 (Bluetooth and USB).

The code published before this change was under the MIT license: its notice stays in [LICENSES/MIT.txt](LICENSES/MIT.txt).
