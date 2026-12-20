#!/usr/bin/env python3
"""USB Serial test client for Jetson Nano <-> Arduino Uno (Python 3.6+ compatible)."""

import argparse
import sys
import time

import serial
from serial.tools import list_ports

DEFAULT_BAUD_RATE = 9600
BOOT_WAIT_S = 2.0
READ_TIMEOUT_S = 2.0


def detect_arduino_port():
    """Auto-detect a single /dev/ttyACM* or /dev/ttyUSB* port."""
    candidates = [
        port.device
        for port in list_ports.comports()
        if port.device.startswith(("/dev/ttyACM", "/dev/ttyUSB"))
    ]
    if len(candidates) == 1:
        return candidates[0]
    if not candidates:
        raise RuntimeError(
            "No Arduino serial port found. Connect the Uno or pass /dev/ttyACM0 / /dev/ttyUSB0."
        )
    raise RuntimeError(
        "Multiple serial ports found ({}); specify one explicitly.".format(", ".join(candidates))
    )


def parse_args():
    parser = argparse.ArgumentParser(description="Send PING and OPEN to Arduino Uno over USB Serial.")
    parser.add_argument("port", nargs="?", default=None, help="Serial port (auto-detected if omitted)")
    parser.add_argument("--baud", type=int, default=DEFAULT_BAUD_RATE, help="Baud rate (default: 9600)")
    return parser.parse_args()


def main():
    args = parse_args()
    try:
        port = args.port or detect_arduino_port()
        with serial.Serial(port, args.baud, timeout=READ_TIMEOUT_S) as ser:
            print("Connected to Arduino on {} at {} baud.".format(port, args.baud))
            time.sleep(BOOT_WAIT_S)
            ser.reset_input_buffer()

            for cmd in (b"PING\n", b"OPEN\n"):
                ser.write(cmd)
                ser.flush()
                response = ser.readline().decode("utf-8", errors="replace").strip()
                print("Sent {} -> Arduino response: {}".format(cmd.decode("ascii").strip(), response))
        return 0
    except Exception as exc:
        print("ERROR:", exc, file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
