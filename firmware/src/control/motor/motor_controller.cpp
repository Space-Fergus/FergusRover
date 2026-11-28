#include "motor_controller.h"

#include "config.h"
#include "pins.h"

// Arduino-ESP32 3.x changed the LEDC API from channel-based to pin-based.
// Keep this module compatible with both Arduino-ESP32 2.x and 3.x.
#if __has_include(<esp_arduino_version.h>)
    #include <esp_arduino_version.h>
#endif

namespace Control {

MotorController::MotorController(bool hardwareEnabled)
    : hardwareEnabled(hardwareEnabled) {}

bool MotorController::begin() {
    ready = false;

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        currentCommands[i] = 0;
        pwmAttached[i] = false;
    }

    // Unit tests use the logical controller without configuring real outputs.
    if (!hardwareEnabled) {
        ready = true;
        return true;
    }

    // Configure every GPIO to its inactive level before attaching any LEDC
    // channel. If one attachment fails, the remaining PWM pins are still low.
    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        pinMode(Pins::Motors::DIR_PINS[i], OUTPUT);
        digitalWrite(Pins::Motors::DIR_PINS[i], LOW);
        pinMode(Pins::Motors::PWM_PINS[i], OUTPUT);
        digitalWrite(Pins::Motors::PWM_PINS[i], LOW);
    }

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
        if (!ledcAttach(
                Pins::Motors::PWM_PINS[i],
                Config::Motors::PWM_FREQUENCY_HZ,
                Config::Motors::PWM_RESOLUTION_BITS)) {
            forceAllPwmLow();
            return false;
        }
#else
        const uint8_t channel = Config::Motors::PWM_CHANNEL_START + i;
        const double actualFrequency = ledcSetup(
            channel,
            Config::Motors::PWM_FREQUENCY_HZ,
            Config::Motors::PWM_RESOLUTION_BITS
        );

        if (actualFrequency <= 0.0) {
            forceAllPwmLow();
            return false;
        }

        ledcAttachPin(Pins::Motors::PWM_PINS[i], channel);
#endif

        pwmAttached[i] = true;

        if (!writeDuty(i, 0)) {
            forceAllPwmLow();
            return false;
        }
    }

    ready = true;
    if (!stop()) {
        ready = false;
        forceAllPwmLow();
        return false;
    }
    return true;
}

bool MotorController::writeDuty(uint8_t motorIndex, uint16_t duty) {
    if (!hardwareEnabled) {
        return true;
    }

    if (motorIndex >= Protocol::MOTOR_COUNT || !pwmAttached[motorIndex]) {
        return false;
    }

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
    return ledcWrite(Pins::Motors::PWM_PINS[motorIndex], duty);
#else
    const uint8_t channel = Config::Motors::PWM_CHANNEL_START + motorIndex;
    ledcWrite(channel, duty);
    return true;
#endif
}

bool MotorController::applyMotorCommand(
    uint8_t motorIndex,
    int32_t command
) {
    if (!hardwareEnabled) {
        return true;
    }

    if (command == 0) {
        return writeDuty(motorIndex, 0);
    }

    const bool logicalForward = command > 0;
    const bool physicalDirectionHigh =
        logicalForward != Pins::Motors::DIRECTION_INVERTED[motorIndex];

    const bool wasMoving = currentCommands[motorIndex] != 0;
    const bool wasLogicalForward = currentCommands[motorIndex] > 0;
    const bool directionChanged =
        !wasMoving || (wasLogicalForward != logicalForward);

    // Remove PWM before changing DIR so a direction transition is not made
    // while the requested drive duty is still being applied.
    if (directionChanged) {
        if (!writeDuty(motorIndex, 0)) {
            return false;
        }

        digitalWrite(
            Pins::Motors::DIR_PINS[motorIndex],
            physicalDirectionHigh ? HIGH : LOW
        );
    }

    const uint16_t magnitude = static_cast<uint16_t>(
        command > 0 ? command : -command
    );
    const uint16_t duty = static_cast<uint16_t>(
        (static_cast<uint32_t>(magnitude) * Config::Motors::PWM_MAX_DUTY) / 100U
    );

    return writeDuty(motorIndex, duty);
}

bool MotorController::setMotorCommands(
    const int32_t commands[Protocol::MOTOR_COUNT]
) {
    if (!ready || commands == nullptr) {
        return false;
    }

    // Validate the full array before changing any output.
    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        if (commands[i] < -100 || commands[i] > 100) {
            return false;
        }
    }

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        if (!applyMotorCommand(i, commands[i])) {
            stop();
            return false;
        }
        currentCommands[i] = commands[i];
    }

    return true;
}

void MotorController::forceAllPwmLow() {
    if (!hardwareEnabled) {
        return;
    }

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        if (pwmAttached[i]) {
            writeDuty(i, 0);
        } else {
            // Before PWM is attached, the GPIO is still configured as output.
            digitalWrite(Pins::Motors::PWM_PINS[i], LOW);
        }
        currentCommands[i] = 0;
    }
}

bool MotorController::stop() {
    bool success = true;

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        if (hardwareEnabled && ready && !writeDuty(i, 0)) {
            success = false;
        }
        currentCommands[i] = 0;
    }

    return success;
}

void MotorController::getMotorCommands(
    int32_t commands[Protocol::MOTOR_COUNT]
) const {
    if (commands == nullptr) {
        return;
    }

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
        commands[i] = currentCommands[i];
    }
}

bool MotorController::isReady() const {
    return ready;
}

} // namespace Control
