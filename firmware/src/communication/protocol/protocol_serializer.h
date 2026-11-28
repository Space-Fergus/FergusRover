#pragma once

#include <Arduino.h>
#include "protocol_types.h"

namespace Protocol {

// Converts ESP32 response structures into newline-free JSON payloads.
class ProtocolSerializer {
public:
    bool serializeAck(const AckMessage& ack, String& json) const;
};

} // namespace Protocol
