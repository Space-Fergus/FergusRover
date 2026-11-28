#ifndef UNIT_TEST

#include <Arduino.h>

#include "communication/uart_transport.h"
#include "communication/protocol/protocol_handler.h"
#include "communication/protocol/protocol_serializer.h"

<<<<<<< Updated upstream
// Communication objects.
UartTransport uart;
Protocol::ProtocolHandler protocolHandler;
=======
UartTransport uart;
Protocol::ProtocolHandler protocolHandler;
Protocol::ProtocolSerializer protocolSerializer;
>>>>>>> Stashed changes

void setup() {
    Serial.begin(115200);

    uart.begin();

<<<<<<< Updated upstream
    Serial.println("Rover started");
    Serial.println("Protocol Layer initialized");
    Serial.println("Safety Layer initialized");
}

void loop() {
    // Check safety conditions on every loop iteration.
    protocolHandler.update();

    String message;

    // Check for a complete incoming UART message.
    if (uart.receiveMessage(message)) {

        Serial.print("Received: ");
        Serial.println(message);

        // Process the incoming JSON message.
        Protocol::HandlerResult result = protocolHandler.handle(message);

        Serial.print("Parsed: ");
        Serial.println(result.parsed ? "YES" : "NO");

        Serial.print("Valid: ");
        Serial.println(result.valid ? "YES" : "NO");

        Serial.print("Command ready: ");
        Serial.println(result.commandReady ? "YES" : "NO");

        Serial.print("ACK required: ");
        Serial.println(result.ackRequired ? "YES" : "NO");

        Serial.println("-------------------------");
=======
    if (protocolHandler.begin()) {
        Serial.println("[Startup] UART protocol initialized");
        Serial.println("[Startup] Motor outputs initialized in STOPPED state");
    } else {
        Serial.println("[Startup] ERROR: motor output initialization failed");
        Serial.println("[Startup] Drive commands will remain rejected");
    }
}

void loop() {
    // The timeout is evaluated on every loop, not only when UART data arrives.
    protocolHandler.update();

    String incomingJson;
    if (!uart.receiveMessage(incomingJson)) {
        return;
>>>>>>> Stashed changes
    }

    Protocol::HandlerResult result = protocolHandler.handle(incomingJson);

    // Drive messages intentionally have no ACK. STOP and CLEAR_FAULT do.
    if (result.ackReady) {
        String responseJson;
        if (protocolSerializer.serializeAck(result.ack, responseJson)) {
            if (!uart.sendMessage(responseJson)) {
                Serial.println("[UART] Failed to transmit ACK");
            }
        } else {
            Serial.println("[Protocol] Failed to serialize ACK");
        }
    }

    // USB serial is for local diagnostics only. UART2 remains the Pi link.
    if (!result.parsed) {
        Serial.println("[Protocol] Ignored malformed JSON frame");
    } else if (!result.valid) {
        Serial.println("[Protocol] Message rejected during validation");
    } else if (!result.commandReady) {
        Serial.println("[Protocol] Command rejected by control/safety layer");
    }
}

#endif
