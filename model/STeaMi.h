#pragma once

#include "CodalCompat.h"
#include "CodalComponent.h"
#include "CodalDevice.h"
#include "CodalDmesg.h"
#include "CodalFiber.h"
#include "CodalHeapAllocator.h"
#include "ErrorNo.h"
#include "ManagedString.h"
#include "ManagedType.h"
#include "MessageBus.h"
#include "STM32I2C.h"
#include "STM32LowLevelTimer.h"
#include "STM32SPI.h"
#include "STM32Serial.h"
#include "STeaMiIO.h"
#include "Timer.h"

// Status flag values
#define DEVICE_INITIALIZED 0x01

namespace codal {
/**
 * Class definition for a STeaMi device.
 *
 * Represents the device as a whole, and includes member variables that represent various device drivers
 * used to control aspects of the STeaMi.
 */
class STeaMi : public CodalComponent {
  public:
    STM32LowLevelTimer lowLevelTimer;
    Timer timer;
    MessageBus messageBus;
    STeaMiIO io;

    STM32Serial serial;
    STM32I2C i2cInt;
    STM32I2C i2cExt;
    STM32SPI spiExt;
    STM32SPI spiInt;

    /**
     * Constructor.
     *
     * Create a representation of the STeaMi board, which includes member variables
     * that represent various device drivers used to control aspects of the board.
     */
    STeaMi();

    /**
     * Post constructor initialisation method.
     *
     * Starts the fiber scheduler, then initialises every registered component.
     *
     * @return DEVICE_OK, or DEVICE_NOT_SUPPORTED if the device is already initialised.
     *
     * @note Call it before using any other member of this class.
     */
    int init() override final;

    /**
     * Return the serial number of this device.
     *
     * @return A ManagedString representing the serial number of this device.
     *
     * @code
     * ManagedString serialNumber = steami.getSerial();
     * @endcode
     */
    static ManagedString getSerial();

    /**
     * Delay execution for the given amount of time.
     *
     * If the scheduler is running, this will deschedule the current fiber and perform
     * a power efficient, concurrent sleep operation.
     *
     * If the scheduler is disabled or we're running in an interrupt context, this
     * will revert to a busy wait.
     *
     * Alternatively: wait, wait_ms, wait_us can be used which will perform a blocking sleep
     * operation.
     *
     * @param milliseconds the amount of time, in ms, to wait for. This number cannot be negative.
     *
     * @code
     * steami.sleep(20); // sleep for 20ms
     * @endcode
     *
     * @note The granularity is the period of the scheduler tick (SCHEDULER_TICK_PERIOD_US).
     */
    void sleep(uint32_t milliseconds);

    /**
     * A periodic callback invoked by the fiber scheduler idle thread.
     * We use this for any low priority, background housekeeping.
     */
    virtual void idleCallback() override { codal_dmesg_flush(); }

    /**
     * Periodic callback from Device system timer.
     *
     */
    virtual void periodicCallback() override {}

    /**
     * Determine the time since this STeaMi was last reset.
     *
     * @return The time since the last reset, in milliseconds.
     *
     * @note This value overflows after about 49 days (32 bits).
     */
    unsigned long systemTime();
};

extern STeaMi* default_device_instance;
}  // namespace codal
