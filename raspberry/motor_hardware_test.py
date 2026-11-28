#!/usr/bin/env python3
"""Sequential, low-command-level hardware test for the six rover motors.

Raspberry Pi sends JSON commands over UART. ESP32 owns all motor GPIO/PWM.
Only one motor is commanded at a time. The test profile is hard-capped at 20%.
"""

from __future__ import annotations

import argparse
import json
import sys
import time
from dataclasses import dataclass
from typing import Any

try:
    import serial
    from serial import SerialException
except ImportError as exc:  # pragma: no cover - depends on target environment
    raise SystemExit(
        "pyserial is missing. Install it with: python3 -m pip install pyserial"
    ) from exc


UART_PORT = "/dev/serial0"
UART_BAUD_RATE = 115200
UART_TIMEOUT_S = 0.20
UART_WRITE_TIMEOUT_S = 0.20

# Must remain comfortably below the ESP32's 250 ms drive-command timeout.
DRIVE_INTERVAL_S = 0.050
DRIVE_TIMEOUT_S = 0.250
ACK_TIMEOUT_S = 2.0

MOTOR_COUNT = 6
MAX_TEST_COMMAND = 20  # Hard safety cap: this script never sends > +/-20.
STEP_DURATION_S = 5.0

# A scaled-down version of the requested 100/80/60/40/20 progression.
# It exercises several PWM command levels without requesting full output.
TEST_LEVELS = (20, 16, 12, 8, 4)

# This order MUST match firmware/include/pins.h and Protocol::MotorIndex.
MOTORS = (
    "Front Left",
    "Rear Left",
    "Front Right",
    "Rear Right",
    "Middle Left",
    "Middle Right",
)


@dataclass
class Sequence:
    value: int

    def take(self) -> int:
        current = self.value
        self.value = (self.value + 1) & 0xFFFFFFFF
        return current


def encode_message(message: dict[str, Any]) -> bytes:
    """Encode one compact JSON Lines frame."""
    return (json.dumps(message, separators=(",", ":")) + "\n").encode("utf-8")


def send_message(uart: serial.Serial, message: dict[str, Any]) -> None:
    payload = encode_message(message)
    written = uart.write(payload)
    if written != len(payload):
        raise SerialException(
            f"UART write incomplete: sent {written} of {len(payload)} bytes"
        )
    uart.flush()


def send_drive(
    uart: serial.Serial,
    sequence: Sequence,
    motor_index: int,
    signed_percent: int,
) -> None:
    if not 0 <= motor_index < MOTOR_COUNT:
        raise ValueError(f"Invalid motor index: {motor_index}")
    if abs(signed_percent) > MAX_TEST_COMMAND:
        raise ValueError(
            f"Command {signed_percent} exceeds hard limit +/-{MAX_TEST_COMMAND}"
        )

    values = [0] * MOTOR_COUNT
    values[motor_index] = signed_percent

    send_message(
        uart,
        {
            "v": 1,
            "type": "drive",
            "seq_num": sequence.take(),
            "motors": values,
        },
    )


def wait_for_ack(
    uart: serial.Serial,
    expected_sequence: int,
    timeout_s: float = ACK_TIMEOUT_S,
) -> dict[str, Any]:
    """Wait for the ACK matching a STOP command; ignore unrelated lines."""
    deadline = time.monotonic() + timeout_s

    while time.monotonic() < deadline:
        raw = uart.readline()
        if not raw:
            continue

        line = raw.decode("utf-8", errors="replace").strip()
        try:
            response = json.loads(line)
        except json.JSONDecodeError:
            print(f"RX (not JSON/ACK): {line}")
            continue

        if response.get("type") != "ack":
            print(f"RX (unhandled frame): {response}")
            continue

        if response.get("seq_num") != expected_sequence:
            print(f"RX (ACK for another sequence): {response}")
            continue

        print(f"RX ACK: {response}")
        return response

    raise TimeoutError(
        f"No ACK for STOP seq_num={expected_sequence} within {timeout_s:.1f}s"
    )


def send_stop_and_check(uart: serial.Serial, sequence: Sequence) -> None:
    stop_sequence = sequence.take()
    send_message(
        uart,
        {
            "v": 1,
            "type": "stop",
            "seq_num": stop_sequence,
        },
    )
    print(f"TX STOP seq_num={stop_sequence}")

    ack = wait_for_ack(uart, stop_sequence)
    if ack.get("status") != "accepted":
        reason = ack.get("reason", "unspecified")
        raise RuntimeError(f"ESP32 rejected STOP: {reason}")


def run_drive_stage(
    uart: serial.Serial,
    sequence: Sequence,
    motor_index: int,
    signed_percent: int,
    duration_s: float,
) -> None:
    """Refresh one motor's drive command at 20 Hz for the whole stage."""
    direction = "FORWARD" if signed_percent > 0 else "REVERSE"
    print(
        f"  {direction:7s} | {MOTORS[motor_index]:12s} | "
        f"command={abs(signed_percent):2d}% | duration={duration_s:.1f}s"
    )

    deadline = time.monotonic() + duration_s
    next_transmission = time.monotonic()

    while True:
        now = time.monotonic()
        if now >= deadline:
            break

        if now >= next_transmission:
            send_drive(uart, sequence, motor_index, signed_percent)
            next_transmission += DRIVE_INTERVAL_S

            # If the OS delayed this process, do not send a burst of stale frames.
            if next_transmission < now - DRIVE_INTERVAL_S:
                next_transmission = now + DRIVE_INTERVAL_S

        sleep_for = min(
            max(0.0, next_transmission - time.monotonic()),
            max(0.0, deadline - time.monotonic()),
        )
        if sleep_for > 0:
            time.sleep(sleep_for)


def run_motor_test(uart: serial.Serial, sequence: Sequence) -> None:
    total = len(MOTORS)

    for motor_index, motor_name in enumerate(MOTORS):
        print("\n" + "=" * 64)
        print(f"MOTOR {motor_index + 1}/{total}: {motor_name}")
        print("=" * 64)

        print("Forward direction profile:")
        for level in TEST_LEVELS:
            run_drive_stage(
                uart,
                sequence,
                motor_index,
                signed_percent=level,
                duration_s=STEP_DURATION_S,
            )

        print("Stopping before changing direction...")
        send_stop_and_check(uart, sequence)
        time.sleep(0.75)

        print("Reverse direction profile:")
        for level in TEST_LEVELS:
            run_drive_stage(
                uart,
                sequence,
                motor_index,
                signed_percent=-level,
                duration_s=STEP_DURATION_S,
            )

        print("Stopping motor...")
        send_stop_and_check(uart, sequence)
        time.sleep(0.75)

    print("\nAll six motor command sequences completed.")


def parse_args() -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description=(
            "Sequential low-command-level test of six ESP32-controlled rover motors. "
            "The transmitted command is hard-capped at +/-20%."
        )
    )
    parser.add_argument(
        "--port",
        default=UART_PORT,
        help=f"Raspberry Pi UART device (default: {UART_PORT})",
    )
    parser.add_argument(
        "--seq-start",
        type=int,
        default=1,
        help="Initial uint32 sequence number (default: 1; reset ESP32 first)",
    )
    args = parser.parse_args()

    if not 0 <= args.seq_start <= 0xFFFFFFFF:
        parser.error("--seq-start must be in range 0..4294967295")

    return args


def main() -> int:
    args = parse_args()
    sequence = Sequence(args.seq_start)

    print("FERGUS ARES — SEQUENTIAL MOTOR HARDWARE TEST")
    print(f"UART: {args.port} @ {UART_BAUD_RATE} baud")
    print(f"Drive refresh: {DRIVE_INTERVAL_S * 1000:.0f} ms")
    print(f"Per-stage duration: {STEP_DURATION_S:.1f} s")
    print(f"Hard command limit: +/-{MAX_TEST_COMMAND}%")
    print(f"Motors: {', '.join(MOTORS)}")
    print("Only one motor is commanded at a time; all other commands remain zero.")
    print()
    print("Before starting, a qualified supervisor must verify that:")
    print("  - the rover is secured on a suitable test stand and its wheels are clear;")
    print("  - a physical motor-power cutoff is immediately accessible;")
    print("  - the supply, wiring, driver current rating and cooling are appropriate;")
    print("  - the ESP32 firmware was built with the uploaded pins.h/config.h.")
    print()
    print("Reset the ESP32 immediately before this run (sequence starts at 1).")

    confirmation = input("Type TEST to begin the capped test: ").strip()
    if confirmation != "TEST":
        print("Cancelled; no UART commands were sent.")
        return 0

    uart: serial.Serial | None = None
    try:
        uart = serial.Serial(
            port=args.port,
            baudrate=UART_BAUD_RATE,
            timeout=UART_TIMEOUT_S,
            write_timeout=UART_WRITE_TIMEOUT_S,
        )
        time.sleep(0.2)
        print("\nUART opened.")

        # Confirm the firmware is responding and leave all outputs stopped.
        send_stop_and_check(uart, sequence)
        time.sleep(0.5)

        run_motor_test(uart, sequence)
        send_stop_and_check(uart, sequence)
        print("\nTEST FINISHED: final STOP acknowledged by ESP32.")
        return 0

    except KeyboardInterrupt:
        print("\nInterrupted by operator.", file=sys.stderr)
        return 130
    except (SerialException, TimeoutError, RuntimeError, ValueError) as exc:
        print(f"\nTEST ABORTED: {exc}", file=sys.stderr)
        return 1
    finally:
        if uart is not None and uart.is_open:
            # Best-effort stop on every exit path, including Ctrl+C/errors.
            try:
                emergency_sequence = sequence.take()
                send_message(
                    uart,
                    {
                        "v": 1,
                        "type": "stop",
                        "seq_num": emergency_sequence,
                    },
                )
                uart.readline()
                print("Best-effort final STOP sent.")
            except Exception as exc:  # noqa: BLE001 - cleanup must not mask result
                print(f"WARNING: final STOP could not be confirmed: {exc}", file=sys.stderr)
            uart.close()


if __name__ == "__main__":
    raise SystemExit(main())
