#include "STeaMi.h"

#include "STeaMiEyes.h"

// A program sets it to 0 in the `config` of codal.json to keep the display as it is.
#ifndef STEAMI_BOOT_EYES
    #define STEAMI_BOOT_EYES 1
#endif

using namespace codal;

STeaMi* codal::default_device_instance = nullptr;

#if CONFIG_ENABLED(DMESG_SERIAL_DEBUG) && DEVICE_DMESG_BUFFER_SIZE > 0
extern "C" int __io_putchar(int ch);

/**
 * Writes the content of the DMESG buffer on the serial port, then empties it.
 */
static void flushDmesgToSerial()
{
    for (uint32_t i = 0; i < codalLogStore.ptr; i++) {
        __io_putchar(codalLogStore.buffer[i]);
    }
    codalLogStore.ptr = 0;
}
#endif

STeaMi::STeaMi()
    : lowLevelTimer(TIM2, TIM2_IRQn),
      timer(lowLevelTimer),
      io(),
      serial(io.serialTx, io.serialRx),
      i2cInt(io.intSda, io.intScl),
      i2cExt(io.extSda, io.extScl),
      spiExt(io.miso, io.mosi, io.sck),
      spiInt(io.dcDisplay, io.mosiDisplay, io.sckDisplay)
{
    // Clear our status
    status                  = 0;
    default_device_instance = this;
    default_serial_debug    = &serial;

    // The same speed as in Arduino and MicroPython. On the internal bus, it also makes the cut transfers much rarer:
    // without a battery, the gauge of the board starts again about twice a second.
    i2cInt.setFrequency(100'000);
    i2cExt.setFrequency(100'000);
}

int STeaMi::init()
{
    if ((status & DEVICE_INITIALIZED) != 0) {
        return DEVICE_NOT_SUPPORTED;
    }
    status |= DEVICE_INITIALIZED;

#if CONFIG_ENABLED(DMESG_SERIAL_DEBUG) && DEVICE_DMESG_BUFFER_SIZE > 0
    codal_dmesg_set_flush_fn(flushDmesgToSerial);
#endif

    // Bring up fiber scheduler.
    scheduler_init(messageBus);

    // The device is itself a registered component: skip it.
    for (CodalComponent* component : CodalComponent::components) {
        if (component != nullptr && component != this) {
            component->init();
        }
    }

    status |= DEVICE_COMPONENT_STATUS_IDLE_TICK;

#if CONFIG_ENABLED(STEAMI_BOOT_EYES)
    showEyes(*this);
#endif

    return DEVICE_OK;
}

ManagedString STeaMi::getSerial()
{
    // A 64 bit number has at most 20 decimal digits.
    char digits[21];
    char* start = &digits[sizeof(digits) - 1];
    uint64_t n  = target_get_serial();

    *start      = '\0';
    do {
        *--start = static_cast<char>('0' + n % 10);
        n /= 10;
    } while (n > 0);

    return ManagedString(start);
}

void STeaMi::sleep(uint32_t milliseconds)
{
    fiber_sleep(milliseconds);
}

unsigned long STeaMi::systemTime()
{
    return system_timer_current_time();
}
