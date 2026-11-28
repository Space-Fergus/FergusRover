#pragma once

#include <Arduino.h>
#include "communication/protocol/protocol_types.h"

namespace Control {

class MotorController {
public:
    // Set hardwareEnabled=false in unit tests to avoid touching motor GPIO/PWM.
    explicit MotorController(bool hardwareEnabled = true);

    bool begin();

    bool setMotorCommands(
        const int32_t commands[Protocol::MOTOR_COUNT]
    );

    bool stop();

    void getMotorCommands(
        int32_t commands[Protocol::MOTOR_COUNT]
    ) const;

    bool isReady() const;

private:
    bool hardwareEnabled;
    bool ready = false;

    int32_t currentCommands[Protocol::MOTOR_COUNT] = {};
    bool pwmAttached[Protocol::MOTOR_COUNT] = {};

    bool writeDuty(uint8_t motorIndex, uint16_t duty);
    bool applyMotorCommand(uint8_t motorIndex, int32_t command);
    void forceAllPwmLow();
};

} // namespace Control
