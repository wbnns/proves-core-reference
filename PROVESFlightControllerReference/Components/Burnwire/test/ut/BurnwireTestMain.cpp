// ======================================================================
// \title  BurnwireTestMain.cpp
// \brief  cpp file for Burnwire component test main function
// ======================================================================

#include "BurnwireTester.hpp"

TEST(Nominal, StartCommand) {
    Components::BurnwireTester tester;
    tester.testStartCommand();
}

TEST(Nominal, FirstTickDrivesBothPins) {
    Components::BurnwireTester tester;
    tester.testFirstTickDrivesBothPins();
}

TEST(Nominal, StopCommand) {
    Components::BurnwireTester tester;
    tester.testStopCommand();
}

TEST(Nominal, StartStopPorts) {
    Components::BurnwireTester tester;
    tester.testStartStopPorts();
}

TEST(Nominal, StopBeforeFirstTick) {
    Components::BurnwireTester tester;
    tester.testStopBeforeFirstTick();
}

TEST(Nominal, IdleTicksDoNothing) {
    Components::BurnwireTester tester;
    tester.testIdleTicksDoNothing();
}

TEST(SafetyTimer, DefaultStopsOnTenthTick) {
    Components::BurnwireTester tester;
    tester.testSafetyTimerDefault();
}

TEST(SafetyTimer, FollowsParameter) {
    Components::BurnwireTester tester;
    tester.testSafetyTimerFollowsParameter();
}

TEST(SafetyTimer, LoweredDuringBurn) {
    Components::BurnwireTester tester;
    tester.testSafetyTimerLoweredDuringBurn();
}

TEST(SafetyTimer, ZeroAndOneStopOnFirstTick) {
    Components::BurnwireTester tester;
    tester.testSafetyTimerZeroAndOne();
}

TEST(SafetyTimer, RestartResetsCount) {
    Components::BurnwireTester tester;
    tester.testRestartResetsSafetyTimer();
}

TEST(Error, GpioFailureIsTolerated) {
    Components::BurnwireTester tester;
    tester.testGpioFailureIsTolerated();
}

int main(int argc, char** argv) {
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
