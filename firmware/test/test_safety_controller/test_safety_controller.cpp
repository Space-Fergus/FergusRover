#include <Arduino.h>
#include <unity.h>

#include "control/safety/safety_controller.h"
#include "control/command/command_dispatcher.h"

Control::SafetyController safetyController;

void setUp() {
    // STOP deliberately cannot clear FAIL_STOPPED. Reset test state explicitly.
    if (safetyController.getState() == Control::SafetyState::FailStopped) {
        safetyController.handleClearFault();
    }
    safetyController.handleStop();
}

void tearDown() {}

void test_initial_state_is_stopped() {
    TEST_ASSERT_EQUAL(
        Control::SafetyState::Stopped,
        safetyController.getState()
    );
}

void test_stop_sets_stopped_state() {
    safetyController.handleStop();

    TEST_ASSERT_EQUAL(
        Control::SafetyState::Stopped,
        safetyController.getState()
    );
}

void test_clear_fault_is_rejected_when_not_faulted() {
    TEST_ASSERT_FALSE(safetyController.handleClearFault());
}

void test_drive_timeout_causes_fail_stopped() {
    Protocol::IncomingMessage message;

    message.type = Protocol::MessageType::Drive;
    message.motors[0] = 10;

    TEST_ASSERT_TRUE(safetyController.handleDrive(message));

    TEST_ASSERT_EQUAL(
        Control::SafetyState::Driving,
        safetyController.getState()
    );

    delay(300);
    safetyController.update();

    TEST_ASSERT_EQUAL(
        Control::SafetyState::FailStopped,
        safetyController.getState()
    );
}

void test_clear_fault_recovers_from_fail_stopped() {
    Protocol::IncomingMessage message;

    message.type = Protocol::MessageType::Drive;
    message.motors[0] = 10;

    safetyController.handleDrive(message);

    delay(300);
    safetyController.update();

    TEST_ASSERT_EQUAL(
        Control::SafetyState::FailStopped,
        safetyController.getState()
    );

    TEST_ASSERT_TRUE(safetyController.handleClearFault());

    TEST_ASSERT_EQUAL(
        Control::SafetyState::Stopped,
        safetyController.getState()
    );
}

void test_drive_is_rejected_after_fail_stopped() {
    Protocol::IncomingMessage message;

    message.type = Protocol::MessageType::Drive;
    message.motors[0] = 10;

    safetyController.handleDrive(message);

    delay(300);
    safetyController.update();

    TEST_ASSERT_FALSE(safetyController.handleDrive(message));

    TEST_ASSERT_EQUAL(
        Control::SafetyState::FailStopped,
        safetyController.getState()
    );
}

void test_stop_does_not_clear_fail_stopped() {
    Protocol::IncomingMessage message{};
    message.type = Protocol::MessageType::Drive;
    message.motors[0] = 10;

    TEST_ASSERT_TRUE(safetyController.handleDrive(message));
    delay(300);
    safetyController.update();
    TEST_ASSERT_EQUAL(Control::SafetyState::FailStopped, safetyController.getState());

    TEST_ASSERT_TRUE(safetyController.handleStop());
    TEST_ASSERT_EQUAL(Control::SafetyState::FailStopped, safetyController.getState());
}

void test_dispatcher_stop_command() {
    Control::CommandDispatcher dispatcher(false);

    TEST_ASSERT_TRUE(dispatcher.begin());

    Protocol::IncomingMessage message{};
    message.type = Protocol::MessageType::Stop;

    bool result = dispatcher.dispatch(message);

    TEST_ASSERT_TRUE(result);
}

void test_dispatcher_clear_fault_command() {
    Control::CommandDispatcher dispatcher(false);

    TEST_ASSERT_TRUE(dispatcher.begin());

    Protocol::IncomingMessage message{};
    message.type = Protocol::MessageType::ClearFault;

    bool result = dispatcher.dispatch(message);

    TEST_ASSERT_FALSE(result);
}

void test_dispatcher_rejects_unknown_command() {
    Control::CommandDispatcher dispatcher(false);
    
    TEST_ASSERT_TRUE(dispatcher.begin());

    Protocol::IncomingMessage message{};
    message.type = static_cast<Protocol::MessageType>(255);

    bool result = dispatcher.dispatch(message);

    TEST_ASSERT_FALSE(result);
}

void setup() {
    UNITY_BEGIN();

    RUN_TEST(test_initial_state_is_stopped);
    RUN_TEST(test_stop_sets_stopped_state);
    RUN_TEST(test_clear_fault_is_rejected_when_not_faulted);
    RUN_TEST(test_drive_timeout_causes_fail_stopped);
    RUN_TEST(test_clear_fault_recovers_from_fail_stopped);
    RUN_TEST(test_drive_is_rejected_after_fail_stopped);
    RUN_TEST(test_stop_does_not_clear_fail_stopped);
    RUN_TEST(test_dispatcher_stop_command);
    RUN_TEST(test_dispatcher_clear_fault_command);
    RUN_TEST(test_dispatcher_rejects_unknown_command);

    UNITY_END();
}

void loop() {
    delay(1000);
}