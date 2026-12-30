// ======================================================================
// \title  BurnwireTester.cpp
// \brief  cpp file for Burnwire component test harness implementation class
// ======================================================================

#include "BurnwireTester.hpp"

namespace Components {

// Default value of the SAFETY_TIMER parameter (see Burnwire.fpp)
static const U32 DEFAULT_SAFETY_TIMER = 10;

// ----------------------------------------------------------------------
// Construction and destruction
// ----------------------------------------------------------------------

BurnwireTester ::BurnwireTester()
    : BurnwireGTestBase("BurnwireTester", BurnwireTester::MAX_HISTORY_SIZE), component("Burnwire") {
    this->initComponents();
    this->connectPorts();
    // Picks up the FPP default of SAFETY_TIMER, as on a board with no stored value
    this->component.loadParameters();
}

BurnwireTester ::~BurnwireTester() {
    this->component.deinit();
}

// ----------------------------------------------------------------------
// Tests
// ----------------------------------------------------------------------

void BurnwireTester ::testStartCommand() {
    REQUIREMENT("BW-002");
    REQUIREMENT("BW-003");
    REQUIREMENT("BW-006");

    const U32 cmdSeq = 10;
    this->sendCmd_START_BURNWIRE(0, cmdSeq);

    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, BurnwireComponentBase::OPCODE_START_BURNWIRE, cmdSeq, Fw::CmdResponse(Fw::CmdResponse::OK));

    // The start and the length of the safety timer are reported
    ASSERT_EVENTS_SIZE(2);
    ASSERT_EVENTS_SetBurnwireState_SIZE(1);
    ASSERT_EVENTS_SetBurnwireState(0, Fw::On::ON);
    ASSERT_EVENTS_SafetyTimerState_SIZE(1);
    ASSERT_EVENTS_SafetyTimerState(0, DEFAULT_SAFETY_TIMER);

    // The command only arms the burn: the pins wait for the rate group
    ASSERT_from_gpioSet_SIZE(0);
}

void BurnwireTester ::testFirstTickDrivesBothPins() {
    REQUIREMENT("BW-004");
    REQUIREMENT("BW-007");

    this->sendCmd_START_BURNWIRE(0, 0);
    this->clearHistory();

    this->tick(1);
    ASSERT_from_gpioSet_SIZE(2);
    this->assertPins(Fw::Logic::HIGH);
    ASSERT_EVENTS_SIZE(1);
    ASSERT_EVENTS_SafetyTimerStatus_SIZE(1);
    ASSERT_EVENTS_SafetyTimerStatus(0, Fw::On::ON);

    // The pins hold their level, so the next tick has nothing to do
    this->clearHistory();
    this->tick(1);
    ASSERT_from_gpioSet_SIZE(0);
    ASSERT_EVENTS_SIZE(0);
}

void BurnwireTester ::testStopCommand() {
    REQUIREMENT("BW-002");
    REQUIREMENT("BW-003");
    REQUIREMENT("BW-004");

    this->sendCmd_START_BURNWIRE(0, 0);
    this->tick(3);
    this->assertPins(Fw::Logic::HIGH);
    this->clearHistory();

    const U32 cmdSeq = 11;
    this->sendCmd_STOP_BURNWIRE(0, cmdSeq);

    ASSERT_CMD_RESPONSE_SIZE(1);
    ASSERT_CMD_RESPONSE(0, BurnwireComponentBase::OPCODE_STOP_BURNWIRE, cmdSeq, Fw::CmdResponse(Fw::CmdResponse::OK));

    // The pins go LOW in the command itself, not on the next tick
    ASSERT_from_gpioSet_SIZE(2);
    this->assertPins(Fw::Logic::LOW);

    ASSERT_EVENTS_SIZE(2);
    ASSERT_EVENTS_SetBurnwireState_SIZE(1);
    ASSERT_EVENTS_SetBurnwireState(0, Fw::On::OFF);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, 3);

    // The burn is over: later ticks, past the safety timer, do nothing
    this->clearHistory();
    this->tick(DEFAULT_SAFETY_TIMER + 1);
    ASSERT_from_gpioSet_SIZE(0);
    ASSERT_EVENTS_SIZE(0);
}

void BurnwireTester ::testStartStopPorts() {
    REQUIREMENT("BW-001");
    REQUIREMENT("BW-003");

    // AntennaDeployer drives the burnwire through these ports
    this->invoke_to_burnStart(0);
    ASSERT_EVENTS_SetBurnwireState_SIZE(1);
    ASSERT_EVENTS_SetBurnwireState(0, Fw::On::ON);
    ASSERT_from_gpioSet_SIZE(0);

    this->tick(1);
    ASSERT_from_gpioSet_SIZE(2);
    this->assertPins(Fw::Logic::HIGH);

    this->clearHistory();
    this->invoke_to_burnStop(0);
    ASSERT_from_gpioSet_SIZE(2);
    this->assertPins(Fw::Logic::LOW);
    ASSERT_EVENTS_SIZE(2);
    ASSERT_EVENTS_SetBurnwireState_SIZE(1);
    ASSERT_EVENTS_SetBurnwireState(0, Fw::On::OFF);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, 1);

    // Signal ports carry no command, so there is nothing to respond to
    ASSERT_CMD_RESPONSE_SIZE(0);
}

void BurnwireTester ::testStopBeforeFirstTick() {
    REQUIREMENT("BW-001");

    this->invoke_to_burnStart(0);
    this->invoke_to_burnStop(0);
    this->tick(2);

    // The stop drives the pins LOW; nothing ever drove them HIGH
    ASSERT_from_gpioSet_SIZE(2);
    ASSERT_from_gpioSet(0, Fw::Logic::LOW);
    ASSERT_from_gpioSet(1, Fw::Logic::LOW);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, 0);
    ASSERT_EVENTS_SafetyTimerStatus_SIZE(0);
}

void BurnwireTester ::testIdleTicksDoNothing() {
    REQUIREMENT("BW-005");

    this->tick(DEFAULT_SAFETY_TIMER + 1);
    ASSERT_from_gpioSet_SIZE(0);
    ASSERT_EVENTS_SIZE(0);
}

void BurnwireTester ::testSafetyTimerDefault() {
    REQUIREMENT("BW-005");
    REQUIREMENT("BW-007");

    this->invoke_to_burnStart(0);
    this->tick(DEFAULT_SAFETY_TIMER - 1);
    this->assertPins(Fw::Logic::HIGH);
    this->clearHistory();

    // Nobody sends a stop: the component ends the burn by itself
    this->tick(1);
    ASSERT_from_gpioSet_SIZE(2);
    this->assertPins(Fw::Logic::LOW);
    ASSERT_EVENTS_SIZE(3);
    ASSERT_EVENTS_SetBurnwireState_SIZE(1);
    ASSERT_EVENTS_SetBurnwireState(0, Fw::On::OFF);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, DEFAULT_SAFETY_TIMER);
    ASSERT_EVENTS_SafetyTimerStatus_SIZE(1);
    ASSERT_EVENTS_SafetyTimerStatus(0, Fw::On::OFF);

    // It stays off
    this->clearHistory();
    this->tick(DEFAULT_SAFETY_TIMER + 1);
    ASSERT_from_gpioSet_SIZE(0);
    ASSERT_EVENTS_SIZE(0);
}

void BurnwireTester ::testSafetyTimerFollowsParameter() {
    REQUIREMENT("BW-005");
    REQUIREMENT("BW-006");

    this->setSafetyTimer(3);
    this->invoke_to_burnStart(0);
    ASSERT_EVENTS_SafetyTimerState_SIZE(1);
    ASSERT_EVENTS_SafetyTimerState(0, 3);

    this->tick(2);
    this->assertPins(Fw::Logic::HIGH);

    this->tick(1);
    this->assertPins(Fw::Logic::LOW);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, 3);
}

void BurnwireTester ::testSafetyTimerLoweredDuringBurn() {
    REQUIREMENT("BW-005");

    this->invoke_to_burnStart(0);
    this->tick(5);
    this->assertPins(Fw::Logic::HIGH);

    // The count is already past the new limit, so the next tick must stop the burn
    this->setSafetyTimer(3);
    this->tick(1);
    this->assertPins(Fw::Logic::LOW);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, 6);
}

void BurnwireTester ::testSafetyTimerZeroAndOne() {
    REQUIREMENT("BW-005");

    // Pins current behavior: 0 does not disable the burn, and 1 does not hold the
    // pins for a second. Both raise the pins and lower them in the same tick.
    for (U32 timer = 0; timer <= 1; timer++) {
        this->clearHistory();
        this->setSafetyTimer(timer);
        this->invoke_to_burnStart(0);
        this->tick(1);

        ASSERT_from_gpioSet_SIZE(4);
        ASSERT_from_gpioSet(0, Fw::Logic::HIGH);
        ASSERT_from_gpioSet(1, Fw::Logic::HIGH);
        ASSERT_from_gpioSet(2, Fw::Logic::LOW);
        ASSERT_from_gpioSet(3, Fw::Logic::LOW);
        this->assertPins(Fw::Logic::LOW);
        ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
        ASSERT_EVENTS_BurnwireEndCount(0, 1);
    }
}

void BurnwireTester ::testRestartResetsSafetyTimer() {
    REQUIREMENT("BW-005");

    // Pins current behavior: each start sets the count back to 0, so a start on
    // every ninth tick holds the pins HIGH for longer than SAFETY_TIMER
    const U32 starts = 3;
    for (U32 i = 0; i < starts; i++) {
        this->invoke_to_burnStart(0);
        this->tick(DEFAULT_SAFETY_TIMER - 1);
        this->assertPins(Fw::Logic::HIGH);
    }

    // 27 ticks so far, and the pins have not been LOW since the first one
    ASSERT_EVENTS_BurnwireEndCount_SIZE(0);
    ASSERT_from_gpioSet_SIZE(starts * 2);
    for (U32 i = 0; i < starts * 2; i++) {
        ASSERT_from_gpioSet(i, Fw::Logic::HIGH);
    }

    // The timer still ends the last burn, and reports only the ticks since the last start
    this->tick(1);
    this->assertPins(Fw::Logic::LOW);
    ASSERT_EVENTS_BurnwireEndCount_SIZE(1);
    ASSERT_EVENTS_BurnwireEndCount(0, DEFAULT_SAFETY_TIMER);
}

void BurnwireTester ::testGpioFailureIsTolerated() {
    // Pins current behavior: the component discards the gpioSet return status, so
    // a failing driver goes unreported. #512 tracks the same behavior in Watchdog.
    this->m_gpioStatus = Drv::GpioStatus::NOT_OPENED;

    this->invoke_to_burnStart(0);
    this->tick(DEFAULT_SAFETY_TIMER);

    // The sequence runs as usual: HIGH on both pins, then LOW on both pins
    ASSERT_from_gpioSet_SIZE(4);
    ASSERT_from_gpioSet(0, Fw::Logic::HIGH);
    ASSERT_from_gpioSet(1, Fw::Logic::HIGH);
    ASSERT_from_gpioSet(2, Fw::Logic::LOW);
    ASSERT_from_gpioSet(3, Fw::Logic::LOW);

    // Only the events of a normal burn: start, timer length, timer on, stop, count, timer off
    ASSERT_EVENTS_SIZE(6);
}

// ----------------------------------------------------------------------
// Handler overrides for typed from ports
// ----------------------------------------------------------------------

Drv::GpioStatus BurnwireTester ::from_gpioSet_handler(FwIndexType portNum, const Fw::Logic& state) {
    this->pushFromPortEntry_gpioSet(state);
    this->m_pins[portNum] = state;
    return this->m_gpioStatus;
}

// ----------------------------------------------------------------------
// Helper functions
// ----------------------------------------------------------------------

void BurnwireTester ::tick(U32 count) {
    for (U32 i = 0; i < count; i++) {
        this->invoke_to_schedIn(0, 0);
    }
}

void BurnwireTester ::setSafetyTimer(U32 ticks) {
    this->paramSet_SAFETY_TIMER(ticks, Fw::ParamValid::VALID);
    this->component.loadParameters();
}

void BurnwireTester ::assertPins(const Fw::Logic& level) {
    for (FwIndexType pin = 0; pin < NUM_PINS; pin++) {
        ASSERT_EQ(this->m_pins[pin], level) << "gpioSet port " << pin;
    }
}

}  // namespace Components
