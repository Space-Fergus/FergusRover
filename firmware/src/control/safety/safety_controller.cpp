#include "safety_controller.h"

<<<<<<< Updated upstream
namespace Control {

void SafetyController::update() {
    if (currentState == SafetyState::Driving) {
        if (millis() - lastDriveTime >= DRIVE_TIMEOUT_MS) {
            currentState = SafetyState::FailStopped;

            Serial.println("[Safety] DRIVE TIMEOUT");
            Serial.println("[Safety] FAIL_STOPPED");
        }
=======
#include "config.h"

namespace Control {

void SafetyController::begin() {
    currentState = SafetyState::Stopped;
    lastDriveTime = 0;
}

void SafetyController::update() {
    if (currentState == SafetyState::Driving &&
        millis() - lastDriveTime >= Config::UART::DRIVE_COMMAND_TIMEOUT_MS) {
        currentState = SafetyState::FailStopped;

        Serial.println("[Safety] DRIVE TIMEOUT");
        Serial.println("[Safety] FAIL_STOPPED");
>>>>>>> Stashed changes
    }
}

bool SafetyController::handleDrive(
    const Protocol::IncomingMessage& message
) {
<<<<<<< Updated upstream
=======
    // A drive message must never release a latched communication fault.
>>>>>>> Stashed changes
    if (currentState == SafetyState::FailStopped) {
        Serial.println("[Safety] DRIVE rejected: fault active");
        return false;
    }

<<<<<<< Updated upstream
    // Check whether at least one motor is commanded to move.
    bool hasMovement = false;

    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; i++) {
=======
    bool hasMovement = false;
    for (uint8_t i = 0; i < Protocol::MOTOR_COUNT; ++i) {
>>>>>>> Stashed changes
        if (message.motors[i] != 0) {
            hasMovement = true;
            break;
        }
    }

<<<<<<< Updated upstream
    // A zero command is treated as a stop.
=======
    // An all-zero drive array is a normal stop, not an active drive heartbeat.
>>>>>>> Stashed changes
    if (!hasMovement) {
        return handleStop();
    }

    lastDriveTime = millis();
    currentState = SafetyState::Driving;
<<<<<<< Updated upstream

    Serial.println("[Safety] State: DRIVING");

=======
    Serial.println("[Safety] State: DRIVING");
>>>>>>> Stashed changes
    return true;
}

bool SafetyController::handleStop() {
<<<<<<< Updated upstream
    currentState = SafetyState::Stopped;
    lastDriveTime = 0;

    Serial.println("[Safety] State: STOPPED");

=======
    // STOP always removes motor demand, but must not clear a latched fault.
    if (currentState == SafetyState::FailStopped) {
        lastDriveTime = 0;
        Serial.println("[Safety] STOP received; FAIL_STOPPED remains latched");
        return true;
    }

    currentState = SafetyState::Stopped;
    lastDriveTime = 0;
    Serial.println("[Safety] State: STOPPED");
>>>>>>> Stashed changes
    return true;
}

bool SafetyController::handleClearFault() {
    if (currentState != SafetyState::FailStopped) {
        Serial.println("[Safety] CLEAR_FAULT rejected: invalid state");
        return false;
    }

    currentState = SafetyState::Stopped;
    lastDriveTime = 0;

    Serial.println("[Safety] Fault cleared");
    Serial.println("[Safety] State: STOPPED");
<<<<<<< Updated upstream

    return true;
}

=======
    return true;
}

void SafetyController::latchFault() {
    currentState = SafetyState::FailStopped;
    lastDriveTime = 0;
    Serial.println("[Safety] FAIL_STOPPED latched");
}

>>>>>>> Stashed changes
SafetyState SafetyController::getState() const {
    return currentState;
}

<<<<<<< Updated upstream
}
=======
} // namespace Control
>>>>>>> Stashed changes
