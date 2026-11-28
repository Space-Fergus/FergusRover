#include <Arduino.h>
#include <unity.h>

#include "control/motor/motor_controller.h"

Control::MotorController motorController(false); // Logic-only tests; no GPIO/PWM output.
void test_begin_initializes_motors_to_zero() {
    TEST_ASSERT_TRUE(motorController.begin());

    int32_t commands[Protocol::MOTOR_COUNT];
    motorController.getMotorCommands(commands);

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; i++) {
        TEST_ASSERT_EQUAL_INT32(0, commands[i]);
    }
}

void test_setMotorCommands_stores_values() {
    int32_t input[Protocol::MOTOR_COUNT] = {
        20, -20, 50, -50, 100, -100
    };

    TEST_ASSERT_TRUE(motorController.setMotorCommands(input));

    int32_t output[Protocol::MOTOR_COUNT];
    motorController.getMotorCommands(output);

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; i++) {
        TEST_ASSERT_EQUAL_INT32(input[i], output[i]);
    }
}

void test_stop_resets_all_values() {
    int32_t input[Protocol::MOTOR_COUNT] = {
        20, -20, 50, -50, 100, -100
    };

    motorController.setMotorCommands(input);
    TEST_ASSERT_TRUE(motorController.stop());

    int32_t output[Protocol::MOTOR_COUNT];
    motorController.getMotorCommands(output);

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; i++) {
        TEST_ASSERT_EQUAL_INT32(0, output[i]);
    }
}

void test_invalid_commands_are_rejected_without_changing_state() {
    int32_t initial[Protocol::MOTOR_COUNT] = {
        10, 20, 30, 40, 50, 60
    };

    motorController.setMotorCommands(initial);

    int32_t invalid[Protocol::MOTOR_COUNT] = {
        10, 20, 30, 40, 50, 101
    };

    TEST_ASSERT_FALSE(motorController.setMotorCommands(invalid));

    int32_t output[Protocol::MOTOR_COUNT];
    motorController.getMotorCommands(output);

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; i++) {
        TEST_ASSERT_EQUAL_INT32(initial[i], output[i]);
    }
}

void test_getMotorCommands_returns_current_state() {
    int32_t input[Protocol::MOTOR_COUNT] = {
        -10, 0, 25, 75, -100, 100
    };

    motorController.setMotorCommands(input);

    int32_t output[Protocol::MOTOR_COUNT];
    motorController.getMotorCommands(output);

    TEST_ASSERT_EQUAL_INT32_ARRAY(
        input, output, Protocol::MOTOR_COUNT
    );
}


void setup() {
    UNITY_BEGIN();
    RUN_TEST(test_begin_initializes_motors_to_zero);
    RUN_TEST(test_setMotorCommands_stores_values);
    RUN_TEST(test_stop_resets_all_values);
    RUN_TEST(test_invalid_commands_are_rejected_without_changing_state);
    RUN_TEST(test_getMotorCommands_returns_current_state);
    UNITY_END();
}

void loop() {
    delay(1000);
}
