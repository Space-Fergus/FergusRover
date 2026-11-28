#pragma once

#include <Arduino.h>

// Handles low-level UART communication and newline-delimited framing.
class UartTransport {
public:
    void begin();

    // Returns one complete, non-empty message without its line terminator.
    bool receiveMessage(String& message);

    // Sends one message followed by '\n'. Returns false if it cannot be sent
    // as one protocol frame within the configured maximum length.
    bool sendMessage(const String& message);

private:
    HardwareSerial serial{2};

    String receiveBuffer;
    bool bufferOverflow = false;
};
