# Fergus ARES Rover — ESP32 Firmware

## Firmware Architecture

The firmware is divided into independent modules. Raspberry Pi communication uses UART2 (`GPIO16` RX, `GPIO17` TX) at 115200 baud. JSON frames are newline-delimited.

### Communication

- `UartTransport` receives and transmits complete newline-delimited frames.
- `ProtocolParser` converts incoming JSON into protocol structures.
- `ProtocolValidator` validates protocol version, required fields and motor values.
- `ProtocolHandler` applies sequence-number freshness checks and coordinates command execution.
- `ProtocolSerializer` serializes ACK messages into JSON.

### Control and Safety

- `CommandDispatcher` routes validated commands.
- `SafetyController` manages `STOPPED`, `DRIVING` and latched `FAIL_STOPPED` states.
- `MotorController` converts signed percentages (`-100..100`) to PWM duty and a DIR output for each of the six driver channels.

The Safety Layer must authorize a drive command before motor outputs are changed. A drive timeout stops all PWM outputs and latches `FAIL_STOPPED`. A normal `stop` command cannot clear this fault. Only an accepted `clear_fault` command returns the state to `STOPPED`; it never starts the motors.

## Motor Array Mapping

The JSON `motors` array uses this order:

| Index | Motor |
|---:|---|
| 0 | Front Left |
| 1 | Rear Left |
| 2 | Front Right |
| 3 | Rear Right |
| 4 | Middle Left |
| 5 | Middle Right |

Pin assignments remain in `include/pins.h`. Per-motor DIR polarity can be inverted through `Pins::Motors::DIRECTION_INVERTED`. Its initial values are all `false`; actual forward direction depends on the motor wiring and installation orientation.

## PWM Configuration

Initial PWM defaults are 20 kHz and 10-bit resolution, configured in `include/config.h`. Confirm that the exact driver modules support these settings. `100` maps to the maximum 10-bit duty value; `-100` selects reverse direction at the same duty; `0` sets PWM duty to zero.

The source supports both Arduino-ESP32 2.x channel-based LEDC calls and 3.x pin-based LEDC calls.

## Protocol Behavior

- Drive messages are sent periodically (initially every 50 ms) while movement is requested.
- The ESP32 drive-command timeout is 250 ms.
- Drive messages do not receive ACKs. `stop` and `clear_fault` do.
- Sequence numbers are unsigned 32-bit values; duplicate/stale messages are rejected.
- The maximum frame size is 128 bytes including `\n`.

See `../docs/protocol/` for the protocol and state-machine documents.

## Build and Test

```bash
pio run
pio test
```

The unit tests construct `MotorController(false)` / `ProtocolHandler(false)` so they do not configure physical motor outputs. The production application uses the default hardware-enabled constructors.

## Raspberry Pi UART Test Utility

`tools/uart_drive_test.py` sends one selected motor command repeatedly at 20 Hz and sends `stop` at the end. It requires `pyserial` and defaults to `/dev/serial0`. It starts at sequence number 1, so reset the ESP32 first or supply a newer `--seq-start` value. The script does not automatically clear a latched safety fault.
