# Communication Architecture

**Project:** Rover  
**Module:** ESP32 Firmware

## 1. Overview

The Communication Layer handles data exchange between Raspberry Pi and ESP32.

It consists of four components:

- **UartTransport** — handles low-level UART communication, message reception, transmission and framing.
- **ProtocolParser** — converts incoming JSON messages into structured C++ data.
- **ProtocolValidator** — checks messages against protocol rules and validates their fields and values.
- **ProtocolHandler** — coordinates protocol processing, validates sequence freshness, communicates with the Control Layer and prepares ACK responses.
- **ProtocolSerializer** — converts ACK structures into JSON response frames.

The Control Layer is responsible for command processing, state management and safety-related coordination.

It consists of:

- **CommandDispatcher** — routes validated commands to the appropriate control components and coordinates their interaction.
- **SafetyController** — manages safety states and evaluates timeout-related conditions.
- **MotorController** — converts signed motor percentages into PWM duty and DIR outputs for the six motor-driver channels, while retaining the current logical command state.

## 2. Data Flow

### 2.1 Incoming Messages

1. `UartTransport` receives a complete message from Raspberry Pi.
2. `ProtocolParser` converts JSON into an `IncomingMessage`.
3. `ProtocolValidator` checks the message.
4. `ProtocolHandler` coordinates the processing of valid commands.
5. `CommandDispatcher` routes the command to the appropriate Control Layer component.
6. The corresponding controller processes the command according to its responsibilities.

### 2.2 Outgoing Messages

1. `ProtocolHandler` prepares an ACK when required.
2. The application layer passes the response to `UartTransport`.
3. `ProtocolSerializer` serializes the ACK as JSON.
4. `UartTransport` sends the newline-terminated frame to Raspberry Pi.

## 3. Module Boundaries

- `UartTransport` does not parse JSON or interpret commands.
- `ProtocolParser` does not validate command execution or control hardware.
- `ProtocolValidator` does not execute commands or manage UART communication.
- `ProtocolHandler` does not directly control motors or implement the safety state machine.
- `ProtocolSerializer` only converts response data to JSON; it does not decide whether an ACK is required.
- `CommandDispatcher` coordinates the Control Layer components.
- `SafetyController` is responsible for safety-state management.
- `MotorController` is responsible for applying motor PWM/DIR outputs and maintaining the logical motor command state.
- The Control Layer is responsible for command processing and rover control logic.

## 4. Safety State Coordination

The safety state machine is responsible for maintaining the system safety state.

The system must distinguish between normal operation, stopped operation and a fault-related stopped state.

### 4.1 Safety States

- `Stopped` — the system is not in an active driving state.
- `Driving` — the system is in an active driving state.
- `FailStopped` — a safety-related fault condition has been detected.

### 4.2 Timeout Handling

Timeout conditions are evaluated by the Safety Layer.

When a timeout-related fault is detected:

1. The safety state transitions to `FailStopped`.
2. The Control Layer must maintain consistent logical state.
3. The system must not automatically resume driving.
4. Recovery requires an explicit recovery procedure.

### 4.3 Recovery

Recovery from `FailStopped` must be explicit.

`CLEAR_FAULT` is a recovery command, not a driving command.

After successful recovery, the system returns to `Stopped`. A new valid driving command is required before entering the driving state again.

## 5. Control Layer Update Cycle

The application loop periodically invokes the ProtocolHandler update cycle.

The update cycle propagates to the Control Layer, where safety-related state updates are evaluated.

The update cycle must not depend exclusively on the arrival of incoming UART messages.

## 6. Related Documentation

- `uart_protocol.md` — message formats and protocol rules.
- `uart_time_param.md` — UART and timing parameters.
- `acknowledgement.md` — ACK rules.
- `uart_fsm.md` — safety state machine.
