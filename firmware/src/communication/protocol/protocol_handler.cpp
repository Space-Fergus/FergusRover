#include "protocol_handler.h"

namespace Protocol {

ProtocolHandler::ProtocolHandler(bool motorHardwareEnabled)
    : dispatcher(motorHardwareEnabled) {}

bool ProtocolHandler::begin() {
    hasLastSequence = false;
    lastSequence = 0;
    return dispatcher.begin();
}

bool ProtocolHandler::isSequenceNewer(uint32_t candidate) const {
    if (!hasLastSequence) {
        return true;
    }

    // Serial-number arithmetic supports uint32_t wrap-around, provided fewer
    // than 2^31 sequence values are outstanding between the two messages.
    const uint32_t difference = candidate - lastSequence;
    return difference != 0U && difference < 0x80000000UL;
}

void ProtocolHandler::prepareAck(
    HandlerResult& result,
    AckStatus status,
    RejectionReason reason
) const {
    if (!result.ackRequired || !result.message.hasSeqNum) {
        return;
    }

    result.ack.version = 1;
    result.ack.seqNum = result.message.seqNum;
    result.ack.status = status;
    result.ack.reason = reason;
    result.ackReady = true;
}

HandlerResult ProtocolHandler::handle(const String& json) {
    HandlerResult result;

    // 1. Parse JSON into a protocol message.
    result.parsed = parser.parse(json, result.message);
    if (!result.parsed) {
        return result;
    }

<<<<<<< Updated upstream
    // Step 2: Determine whether an ACK is required.
=======
    // Protocol v1 deliberately does not ACK periodic drive messages.
>>>>>>> Stashed changes
    result.ackRequired =
        result.message.type == MessageType::Stop ||
        result.message.type == MessageType::ClearFault;

<<<<<<< Updated upstream
    // Step 3: Validate the incoming message.
    RejectionReason reason = RejectionReason::None;

    result.valid = validator.validate(result.message, reason);

    if (!result.valid) {
        if (result.ackRequired && result.message.hasSeqNum) {
            result.ack.version = 1;
            result.ack.seqNum = result.message.seqNum;
            result.ack.status = AckStatus::Rejected;
            result.ack.reason = reason;

            result.ackReady = true;
        }

        return result;
    }

    // Step 4: Dispatch the validated command.
    result.commandReady = dispatcher.dispatch(result.message);

    // Step 5: Build ACK after command processing.
    if (result.ackRequired && result.message.hasSeqNum) {
        result.ack.version = 1;
        result.ack.seqNum = result.message.seqNum;

        if (result.commandReady) {
            result.ack.status = AckStatus::Accepted;
            result.ack.reason = RejectionReason::None;
        } else {
            result.ack.status = AckStatus::Rejected;
            result.ack.reason = RejectionReason::InvalidState;
        }

        result.ackReady = true;
=======
    // 2. Validate message shape, version and values.
    result.valid = validator.validate(
        result.message,
        result.rejectionReason
    );

    if (!result.valid) {
        prepareAck(result, AckStatus::Rejected, result.rejectionReason);
        return result;
    }

    // 3. Reject duplicate or old messages before they can reach the control
    // layer. A protocol-valid message consumes its sequence number even if the
    // current safety state later rejects the command. This prevents an older
    // buffered command from being replayed after a later state transition.
    if (!isSequenceNewer(result.message.seqNum)) {
        result.valid = false;
        result.rejectionReason = RejectionReason::StaleSequence;
        prepareAck(result, AckStatus::Rejected, result.rejectionReason);
        return result;
    }

    // Consume this protocol-valid sequence before dispatch. Invalid JSON or
    // invalid protocol values never advance it.
    hasLastSequence = true;
    lastSequence = result.message.seqNum;

    // 4. Dispatch to the safety/control layer.
    result.commandReady = dispatcher.dispatch(result.message);

    // 5. Only STOP and CLEAR_FAULT produce ACK frames.
    if (result.ackRequired) {
        if (result.commandReady) {
            prepareAck(result, AckStatus::Accepted, RejectionReason::None);
        } else {
            result.rejectionReason = RejectionReason::InvalidState;
            prepareAck(result, AckStatus::Rejected, result.rejectionReason);
        }
>>>>>>> Stashed changes
    }

    return result;
}

void ProtocolHandler::update() {
<<<<<<< Updated upstream
    // Update the Safety Layer.
    dispatcher.update();
}

=======
    dispatcher.update();
>>>>>>> Stashed changes
}

} // namespace Protocol
