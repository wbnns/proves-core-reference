// ======================================================================
// \title  BurnwireTester.hpp
// \brief  hpp file for Burnwire component test harness implementation class
// ======================================================================

#ifndef Components_BurnwireTester_HPP
#define Components_BurnwireTester_HPP

#include "Drv/Ports/GpioStatusEnumAc.hpp"
#include "Fw/Test/UnitTest.hpp"
#include "PROVESFlightControllerReference/Components/Burnwire/Burnwire.hpp"
#include "PROVESFlightControllerReference/Components/Burnwire/BurnwireGTestBase.hpp"

namespace Components {

class BurnwireTester final : public BurnwireGTestBase {
  public:
    // ----------------------------------------------------------------------
    // Constants
    // ----------------------------------------------------------------------

    // Maximum size of histories storing events, telemetry, and port outputs
    static const FwSizeType MAX_HISTORY_SIZE = 20;

    // Instance ID supplied to the component instance under test
    static const FwEnumStoreType TEST_INSTANCE_ID = 0;

    // Number of gpioSet ports; both must be driven to heat the burnwire
    static const FwIndexType NUM_PINS = 2;

  public:
    // ----------------------------------------------------------------------
    // Construction and destruction
    // ----------------------------------------------------------------------

    //! Construct object BurnwireTester
    BurnwireTester();

    //! Destroy object BurnwireTester
    ~BurnwireTester();

  public:
    // ----------------------------------------------------------------------
    // Tests
    // ----------------------------------------------------------------------

    //! START_BURNWIRE responds OK and reports the start; the pins wait for a tick
    void testStartCommand();

    //! The first tick of a burn drives both pins HIGH, and later ticks leave them
    void testFirstTickDrivesBothPins();

    //! STOP_BURNWIRE responds OK, drives both pins LOW and reports the burn time
    void testStopCommand();

    //! burnStart and burnStop act like the commands, without a command response
    void testStartStopPorts();

    //! A stop that arrives before the first tick keeps the pins from going HIGH
    void testStopBeforeFirstTick();

    //! Ticks without a burn touch neither the pins nor the event log
    void testIdleTicksDoNothing();

    //! With the default SAFETY_TIMER the burn stops by itself on tick 10
    void testSafetyTimerDefault();

    //! SAFETY_TIMER sets the tick on which the burn stops
    void testSafetyTimerFollowsParameter();

    //! A SAFETY_TIMER lowered below the current count stops the burn on the next tick
    void testSafetyTimerLoweredDuringBurn();

    //! Pins current behavior: SAFETY_TIMER of 0 or 1 raises and lowers the pins
    //! in the same tick (see #638)
    void testSafetyTimerZeroAndOne();

    //! Pins current behavior: a start during a burn restarts the safety count
    void testRestartResetsSafetyTimer();

    //! Pins current behavior: GPIO status is discarded, so a failing driver
    //! changes nothing (Watchdog has the same behavior, see #512)
    void testGpioFailureIsTolerated();

  private:
    // ----------------------------------------------------------------------
    // Handler overrides for typed from ports
    // ----------------------------------------------------------------------

    //! Override for from_gpioSet: records history, tracks the level of each pin
    //! and returns m_gpioStatus
    Drv::GpioStatus from_gpioSet_handler(FwIndexType portNum,  //!< The port number
                                         const Fw::Logic& state) override;

  private:
    // ----------------------------------------------------------------------
    // Helper functions
    // ----------------------------------------------------------------------

    //! Connect ports
    void connectPorts();

    //! Initialize components
    void initComponents();

    //! Call schedIn the given number of times (one call per second in flight)
    void tick(U32 count);

    //! Set SAFETY_TIMER and load it into the component
    void setSafetyTimer(U32 ticks);

    //! Assert that every pin was last driven to the given level
    void assertPins(const Fw::Logic& level);

  private:
    // ----------------------------------------------------------------------
    // Member variables
    // ----------------------------------------------------------------------

    //! The component under test
    Burnwire component;

    //! Status returned to the component from the from_gpioSet handler
    Drv::GpioStatus m_gpioStatus = Drv::GpioStatus::OP_OK;

    //! Last level driven on each pin. The generated gpioSet history has no port
    //! number, so it cannot tell one pin driven twice from both pins driven once
    Fw::Logic m_pins[NUM_PINS] = {Fw::Logic::LOW, Fw::Logic::LOW};
};

}  // namespace Components

#endif
