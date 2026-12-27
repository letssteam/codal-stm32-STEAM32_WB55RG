#pragma once

#include "STeaMi.h"

namespace codal {

/**
 * Draw the two yellow eyes of the STeaMi on its display, white on the gray one of the V1a and V1b.
 *
 * STeaMi::init() calls it, so that the display never stays with what the last program drew. MicroPython and
 * Arduino show the same eyes. To keep the display as it is, set STEAMI_BOOT_EYES to 0 in the `config` of
 * codal.json.
 *
 * It takes about 0.35 s on a V1c, mostly the times that the display needs to start, and keeps no memory.
 *
 * @return DEVICE_OK, or DEVICE_NOT_SUPPORTED when no sensor tells which display the board has.
 *
 * @note Call it from a fiber, after the start of the scheduler.
 */
int showEyes(STeaMi& steami);

}  // namespace codal
