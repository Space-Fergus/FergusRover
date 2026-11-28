#pragma once

#include <Arduino.h>
#include "communication/protocol/protocol_types.h"

namespace Pins {

// UART communication with Raspberry Pi (ESP32 UART2).
constexpr uint8_t UART_RX = 16;
constexpr uint8_t UART_TX = 17;

// I2C bus.
constexpr uint8_t I2C_SDA = 21;
constexpr uint8_t I2C_SCL = 22;

namespace Motors {

// PWM and DIR pins for the six single-PWM + direction motor-driver channels.
// This order is also the order of the `motors` JSON array.
constexpr uint8_t FRONT_LEFT_PWM = 4;
constexpr uint8_t FRONT_LEFT_DIR = 5;

constexpr uint8_t REAR_LEFT_PWM = 33;
constexpr uint8_t REAR_LEFT_DIR = 14;

constexpr uint8_t FRONT_RIGHT_PWM = 32;
constexpr uint8_t FRONT_RIGHT_DIR = 13;

constexpr uint8_t REAR_RIGHT_PWM = 27;
constexpr uint8_t REAR_RIGHT_DIR = 23;

constexpr uint8_t MIDDLE_LEFT_PWM = 26;
constexpr uint8_t MIDDLE_LEFT_DIR = 19;

constexpr uint8_t MIDDLE_RIGHT_PWM = 25;
constexpr uint8_t MIDDLE_RIGHT_DIR = 18;

// Index order: FL, RL, FR, RR, ML, MR.
constexpr uint8_t PWM_PINS[Protocol::MOTOR_COUNT] = {
    FRONT_LEFT_PWM,
    REAR_LEFT_PWM,
    FRONT_RIGHT_PWM,
    REAR_RIGHT_PWM,
    MIDDLE_LEFT_PWM,
    MIDDLE_RIGHT_PWM
};

constexpr uint8_t DIR_PINS[Protocol::MOTOR_COUNT] = {
    FRONT_LEFT_DIR,
    REAR_LEFT_DIR,
    FRONT_RIGHT_DIR,
    REAR_RIGHT_DIR,
    MIDDLE_LEFT_DIR,
    MIDDLE_RIGHT_DIR
};

// Set an entry to true if that motor's installed orientation/wiring makes its
// DIR polarity opposite to the logical forward direction. These are initial
// defaults, not a claim about the rover's physical motor orientation.
constexpr bool DIRECTION_INVERTED[Protocol::MOTOR_COUNT] = {
    false, false, false, false, false, false
};

} // namespace Motors
} // namespace Pins
