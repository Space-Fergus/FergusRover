#pragma once

#include <Arduino.h>
#include "communication/protocol/protocol_types.h"

namespace Control {

enum class SafetyState {
    Stopped,
    Driving,
    FailStopped
};

class SafetyController {
public:
<<<<<<< Updated upstream
=======
    void begin();
>>>>>>> Stashed changes
    void update();

    bool handleDrive(const Protocol::IncomingMessage& message);
    bool handleStop();
    bool handleClearFault();
<<<<<<< Updated upstream
=======
    void latchFault();
>>>>>>> Stashed changes

    SafetyState getState() const;

private:
    SafetyState currentState = SafetyState::Stopped;
<<<<<<< Updated upstream

    uint32_t lastDriveTime = 0;

    static constexpr uint32_t DRIVE_TIMEOUT_MS = 250;
};

}
=======
    uint32_t lastDriveTime = 0;
};

} // namespace Control
>>>>>>> Stashed changes
