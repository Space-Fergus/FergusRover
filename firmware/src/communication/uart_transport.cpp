#include "uart_transport.h"

#include "config.h"
#include "pins.h"

void UartTransport::begin() {
    serial.begin(
        Config::UART::BAUD_RATE,
        SERIAL_8N1,
        Pins::UART_RX,
        Pins::UART_TX
    );
}

bool UartTransport::receiveMessage(String& message) {
    while (serial.available() > 0) {
        const char incomingByte = static_cast<char>(serial.read());

        if (incomingByte == '\n') {
            if (bufferOverflow) {
                bufferOverflow = false;
                receiveBuffer = "";
                continue;
            }

            // Support CRLF while keeping the newline in the wire-length limit.
            if (receiveBuffer.endsWith("\r")) {
                receiveBuffer.remove(receiveBuffer.length() - 1);
            }

            if (receiveBuffer.length() == 0) {
                continue;
            }

            message = receiveBuffer;
            receiveBuffer = "";
            return true;
        }

        // Once overflowed, discard bytes through the end of this frame.
        if (bufferOverflow) {
            continue;
        }

        // MAX_MESSAGE_LENGTH includes '\n', so at most MAX-1 bytes may be
        // stored before the terminating newline arrives.
        constexpr size_t MAX_PAYLOAD_LENGTH =
            Config::UART::MAX_MESSAGE_LENGTH - 1U;

        if (receiveBuffer.length() < MAX_PAYLOAD_LENGTH) {
            receiveBuffer += incomingByte;
        } else {
            bufferOverflow = true;
            receiveBuffer = "";
        }
    }

    return false;
}

bool UartTransport::sendMessage(const String& message) {
    // A transport frame must be a single line and include room for '\n'.
    if (message.indexOf('\n') >= 0 || message.indexOf('\r') >= 0) {
        return false;
    }

    if (message.length() + 1U > Config::UART::MAX_MESSAGE_LENGTH) {
        return false;
    }

    const size_t written = serial.print(message);
    if (written != message.length()) {
        return false;
    }

    return serial.write('\n') == 1;
}
