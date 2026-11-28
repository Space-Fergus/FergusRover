#pragma once

#include "communication/protocol/protocol_types.h"
#include "control/safety/safety_controller.h"
<<<<<<< Updated upstream
=======
#include "control/motor/motor_controller.h"
>>>>>>> Stashed changes

namespace Control {

class CommandDispatcher {
public:
<<<<<<< Updated upstream
    bool dispatch(const Protocol::IncomingMessage& message);

=======
    // Set motorHardwareEnabled=false for logic-only unit tests.
    explicit CommandDispatcher(bool motorHardwareEnabled = true);

    bool begin();
    bool dispatch(const Protocol::IncomingMessage& message);
>>>>>>> Stashed changes
    void update();

private:
    SafetyController safetyController;
<<<<<<< Updated upstream
=======
    MotorController motorController;
    bool initialized = false;
>>>>>>> Stashed changes

    bool handleDrive(const Protocol::IncomingMessage& message);
    bool handleStop();
    bool handleClearFault();
};

<<<<<<< Updated upstream
}
=======
} // namespace Control
>>>>>>> Stashed changes
