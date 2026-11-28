#include "protocol_serializer.h"

#include <ArduinoJson.h>

namespace Protocol {
namespace {

const char* ackStatusToString(AckStatus status) {
    switch (status) {
        case AckStatus::Accepted:
            return "accepted";
        case AckStatus::Rejected:
        default:
            return "rejected";
    }
}

const char* rejectionReasonToString(RejectionReason reason) {
    switch (reason) {
        case RejectionReason::UnsupportedVersion:
            return "unsupported_version";
        case RejectionReason::InvalidValue:
            return "invalid_value";
        case RejectionReason::InvalidState:
            return "invalid_state";
        case RejectionReason::StaleSequence:
            return "stale_sequence";
        case RejectionReason::None:
        default:
            return "";
    }
}

} // namespace

bool ProtocolSerializer::serializeAck(
    const AckMessage& ack,
    String& json
) const {
    JsonDocument document;

    document["v"] = ack.version;
    document["type"] = "ack";
    document["seq_num"] = ack.seqNum;
    document["status"] = ackStatusToString(ack.status);

    if (ack.status == AckStatus::Rejected &&
        ack.reason != RejectionReason::None) {
        document["reason"] = rejectionReasonToString(ack.reason);
    }

    // ACK frames are short; a fixed buffer avoids heap growth on every ACK.
    char output[128];
    const size_t requiredLength = measureJson(document);

    if (requiredLength >= sizeof(output)) {
        return false;
    }

    const size_t writtenLength = serializeJson(
        document,
        output,
        sizeof(output)
    );

    if (writtenLength != requiredLength) {
        return false;
    }

    json = output;
    return json.length() == requiredLength;
}

} // namespace Protocol
