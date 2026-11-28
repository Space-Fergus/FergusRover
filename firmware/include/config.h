#pragma once

#include <Arduino.h>

// Centralized firmware configuration.
namespace Config {

namespace UART {
    constexpr uint32_t BAUD_RATE = 115200;

    // Includes the terminating newline byte, as defined by uart_time_param.md.
    constexpr size_t MAX_MESSAGE_LENGTH = 128;

    constexpr uint32_t DRIVE_COMMAND_TIMEOUT_MS = 250;
}

namespace Motors {
    // Initial PWM defaults. Confirm that the specific driver modules support
    // this frequency and resolution before connecting motor power.
    constexpr uint32_t PWM_FREQUENCY_HZ = 20000;
    constexpr uint8_t PWM_RESOLUTION_BITS = 10;
    constexpr uint16_t PWM_MAX_DUTY = (1U << PWM_RESOLUTION_BITS) - 1U;
    constexpr uint8_t PWM_CHANNEL_START = 0;
}

} // namespace Config
