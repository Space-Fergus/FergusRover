# UART Communication Protocol — Version 1

## 1. Overview

The Raspberry Pi communicates with the ESP32 via UART (Universal Asynchronous Receiver-Transmitter).

JSON is used as the message format.

Each message is transmitted as a single line ending with a newline character (`\n`). This allows the receiver to identify where each message ends.

The ESP32 is responsible for controlling the rover's motors and ensuring safe operation.

## 2. Message Structure

Each message contains several fields:

| Field | Description |
|---|---|
| `v` | Protocol version |
| `type` | Message type |
| `seq_num` | Sequence number used to identify a message |

The `seq_num` is a sequential identifier assigned by the sender. It allows the sender and receiver to match commands with their corresponding responses.

## 3. Raspberry Pi → ESP32

The Raspberry Pi sends commands to the ESP32.

### 3.1. Drive Command

The `drive` message controls the six DC motors.

Example:

    {
        "v": 1,
        "type": "drive",
        "seq_num": 5,
        "motors": [80, 80, 75, 80, 80, 80]
    }

Fields:

- `v` — protocol version.
- `type` — message type (`drive`).
- `seq_num` — sequential number of the command.
- `motors` — an array containing the commands for all six motors.

Motor command values:

| Value | Meaning |
|---|---|
| `100` | Maximum command in the forward direction |
| `-100` | Maximum command in the reverse direction |
| `0` | Stop |

Values between -100 and 100 represent intermediate motor commands.

The array contains six elements, one for each motor.

The array index mapping used by the firmware is:

| Array index | Logical motor |
|---:|---|
| 0 | Front Left |
| 1 | Rear Left |
| 2 | Front Right |
| 3 | Rear Right |
| 4 | Middle Left |
| 5 | Middle Right |

This mapping is a logical protocol contract. The physical direction polarity of each installed motor is configured independently in `include/pins.h`.

### 3.2. Stop Command

The `stop` message requests an immediate stop of all six motors.

Example:

    {
        "v": 1,
        "type": "stop",
        "seq_num": 6
    }

The ESP32 must stop all motors when it receives a valid stop command.

### 3.3. Clear Fault Command

The `clear_fault` message requests explicit recovery from `FAIL_STOPPED`. It is accepted only while a fault is latched and never starts the motors.

Example:

    {
        "v": 1,
        "type": "clear_fault",
        "seq_num": 7
    }

After an accepted recovery, the state becomes `STOPPED`. A new, newer drive command is required to move.

## 4. ESP32 → Raspberry Pi

The ESP32 sends responses to the Raspberry Pi.

### 4.1. Acknowledgment (ACK)

An ACK message confirms that a command has been received and accepted for execution.

Example:

    {
        "v": 1,
        "type": "ack",
        "seq_num": 5,
        "status": "accepted"
    }

Fields:

- `type` — message type (`ack`).
- `seq_num` — sequence number of the original command.
- `status` — result of command processing.

Possible status values:

- `accepted` — command passed validation and was accepted.
- `rejected` — command was rejected.

The ESP32 must use the same `seq_num` as the corresponding incoming command.

An ACK confirms command acceptance, not necessarily physical motor movement.

## 5. Safety Requirements

The ESP32 must be able to stop the motors independently of the Raspberry Pi, Backend, or Frontend.

The following safety rules apply:

1. The Raspberry Pi periodically sends drive commands while the operator holds a movement key.
2. When the operator releases the key, the Raspberry Pi sends a stop command.
3. The ESP32 monitors the time since the last valid drive command.
4. If no valid drive command is received within a configured timeout, the ESP32 must stop all motors.
5. Invalid messages and commands must never cause unintended motor movement.
6. The ESP32 must validate motor command values before executing them.

A heartbeat message must not extend the drive-command timeout. Only a fully parsed, validated, non-stale, successfully dispatched non-zero drive command refreshes the timeout.

## 6. Protocol Parameters

The initial v1 configuration is:

- UART baud rate: `115200`.
- Drive command transmission interval: `50 ms` (20 Hz).
- Drive-command timeout: `250 ms`.
- Maximum message length: `128 bytes`, including the terminating newline.
- ACK policy: ACK required for `stop` and `clear_fault`; no ACK for periodic `drive`.
- Motor index mapping: FL, RL, FR, RR, ML, MR (indices 0 through 5).

Sequence numbers are unsigned 32-bit integers. The ESP32 accepts only sequence numbers newer than the last protocol-valid message. Comparison uses wrap-around-aware serial-number arithmetic; a difference of zero or at least `2^31` is treated as duplicate/stale. A protocol-valid command consumes its sequence number even if the current safety state rejects execution. Malformed JSON and messages that fail protocol validation do not advance it. The Raspberry Pi should maintain its sequence counter monotonically while connected to an ESP32 session.

Each motor channel uses one PWM output and one direction output. The signed `motors[]` value determines direction and magnitude: positive is logical forward, negative is logical reverse, and zero means no PWM output. The initial firmware defaults are 20 kHz PWM and 10-bit duty resolution; verify these settings against the exact driver module documentation.

## 8. Future Extensions

Future protocol versions may include:

- Servo steering commands.
- Sensor telemetry (MPU6050 and BME280).
- ESP32 status information.
- Battery voltage and current measurements.
- Camera and computer vision status.

These features are outside the scope of Version 1.
