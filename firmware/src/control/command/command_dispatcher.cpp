#include "command_dispatcher.h"

namespace Control {

<<<<<<< Updated upstream
bool CommandDispatcher::dispatch(
    const Protocol::IncomingMessage& message
) {
    switch (message.type) {

=======
CommandDispatcher::CommandDispatcher(bool motorHardwareEnabled)
    : motorController(motorHardwareEnabled) {}

bool CommandDispatcher::begin() {
    safetyController.begin();
    initialized = motorController.begin();

    if (!initialized) {
        Serial.println("[Dispatcher] Motor output initialization failed");
    }

    return initialized;
}

bool CommandDispatcher::dispatch(
    const Protocol::IncomingMessage& message
) {
    if (!initialized) {
        Serial.println("[Dispatcher] Rejected: controller not initialized");
        return false;
    }

    switch (message.type) {
>>>>>>> Stashed changes
        case Protocol::MessageType::Drive:
            return handleDrive(message);

        case Protocol::MessageType::Stop:
            return handleStop();

        case Protocol::MessageType::ClearFault:
            return handleClearFault();

        default:
            Serial.println("[Dispatcher] Unknown command");
            return false;
    }
}

bool CommandDispatcher::handleDrive(
    const Protocol::IncomingMessage& message
) {
<<<<<<< Updated upstream
    Serial.println("[Dispatcher] DRIVE command");

=======
>>>>>>> Stashed changes
    if (!safetyController.handleDrive(message)) {
        return false;
    }

<<<<<<< Updated upstream
    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; i++) {
        Serial.print("Motor ");
        Serial.print(i);
        Serial.print(": ");
        Serial.println(message.motors[i]);
=======
    if (!motorController.setMotorCommands(message.motors)) {
        // Do not leave the safety state in DRIVING if outputs were not applied.
        safetyController.latchFault();
        motorController.stop();
        return false;
>>>>>>> Stashed changes
    }

    return true;
}

bool CommandDispatcher::handleStop() {
<<<<<<< Updated upstream
    Serial.println("[Dispatcher] STOP command");
=======
    // Stop physical outputs first. The safety controller keeps FAIL_STOPPED
    // latched, so this command cannot substitute for explicit recovery.
    const bool outputsStopped = motorController.stop();
    if (!outputsStopped) {
        safetyController.latchFault();
        return false;
    }
>>>>>>> Stashed changes

    return safetyController.handleStop();
}

bool CommandDispatcher::handleClearFault() {
<<<<<<< Updated upstream
    Serial.println("[Dispatcher] CLEAR_FAULT command");

=======
    // Recovery itself never starts the motors.
    if (!motorController.stop()) {
        return false;
    }
>>>>>>> Stashed changes
    return safetyController.handleClearFault();
}

void CommandDispatcher::update() {
<<<<<<< Updated upstream
    safetyController.update();
}

}
=======
    if (!initialized) {
        return;
    }

    safetyController.update();

    if (safetyController.getState() == SafetyState::FailStopped) {
        if (!motorController.stop()) {
            Serial.println("[Dispatcher] ERROR: failed to write zero PWM during fault stop");
        }
    }
}

} // namespace Control
>>>>>>> Stashed changes
