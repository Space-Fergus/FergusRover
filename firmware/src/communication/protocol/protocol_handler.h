#pragma once

#include "protocol_parser.h"
#include "protocol_validator.h"
#include "control/command/command_dispatcher.h"

namespace Protocol {

struct HandlerResult {
    IncomingMessage message;

    bool parsed = false;
    bool valid = false;
    bool commandReady = false;

    bool ackRequired = false;
    bool ackReady = false;

    RejectionReason rejectionReason = RejectionReason::None;
    AckMessage ack;
};

class ProtocolHandler {
public:
    // Set motorHardwareEnabled=false for protocol/logic unit tests.
    explicit ProtocolHandler(bool motorHardwareEnabled = true);

    bool begin();
    HandlerResult handle(const String& json);

<<<<<<< Updated upstream
    // Run periodic control and safety checks.
=======
    // Runs periodic timeout and safety checks independently of UART input.
>>>>>>> Stashed changes
    void update();

private:
    ProtocolParser parser;
    ProtocolValidator validator;
<<<<<<< Updated upstream

    Control::CommandDispatcher dispatcher;
};

}

=======
    Control::CommandDispatcher dispatcher;

    bool hasLastSequence = false;
    uint32_t lastSequence = 0;

    bool isSequenceNewer(uint32_t candidate) const;
    void prepareAck(
        HandlerResult& result,
        AckStatus status,
        RejectionReason reason
    ) const;
};

} // namespace Protocol
>>>>>>> Stashed changes
