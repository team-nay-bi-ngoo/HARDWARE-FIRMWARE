#!/usr/bin/env python3
"""Authorize RFID UIDs on the Jetson and monitor Arduino lock state."""

import argparse
from contextlib import closing
from datetime import datetime
from pathlib import Path
import re
import sqlite3
import sys
import time

UID_LINE = re.compile(r"^UID:((?:[0-9A-Fa-f]{2}){4,10})$")
STATE_LINE = re.compile(r"^STATE:(LOCKED|UNLOCKED)$")
AUTHORIZED_UIDS = {
    "7CD1864F",
    "849CD94F",
    "C5F5D94F",
}
DEFAULT_HISTORY_DB = Path.home() / ".local" / "share" / "smart_lock" / "access_history.db"


def initialize_history(database_path):
    Path(database_path).expanduser().parent.mkdir(parents=True, exist_ok=True)
    with closing(sqlite3.connect(Path(database_path).expanduser())) as connection:
        with connection:
            connection.execute(
                """
                CREATE TABLE IF NOT EXISTS access_history (
                    id INTEGER PRIMARY KEY AUTOINCREMENT,
                    timestamp TEXT NOT NULL,
                    uid TEXT NOT NULL,
                    decision TEXT NOT NULL CHECK (decision IN ('AUTHORIZED', 'DENIED'))
                )
                """
            )


def record_access(database_path, uid, authorized):
    decision = "AUTHORIZED" if authorized else "DENIED"
    timestamp = datetime.now().astimezone().isoformat(timespec="seconds")
    with closing(sqlite3.connect(Path(database_path).expanduser())) as connection:
        with connection:
            connection.execute(
                """
                INSERT INTO access_history (timestamp, uid, decision)
                VALUES (?, ?, ?)
                """,
                (timestamp, uid, decision),
            )


def print_history(database_path, limit):
    with closing(sqlite3.connect(Path(database_path).expanduser())) as connection:
        rows = connection.execute(
            """
            SELECT timestamp, uid, decision
            FROM access_history
            ORDER BY id DESC
            LIMIT ?
            """,
            (limit,),
        ).fetchall()

    if not rows:
        print("No access history recorded.")
        return

    print("Timestamp (local)                 UID             Decision")
    for timestamp, uid, decision in rows:
        print(f"{timestamp:<33} {uid:<15} {decision}")


def detect_port(list_ports):
    candidates = [
        port.device
        for port in list_ports.comports()
        if port.device.startswith(("/dev/ttyACM", "/dev/ttyUSB"))
    ]

    if len(candidates) == 1:
        return candidates[0]
    if not candidates:
        raise RuntimeError(
            "No Arduino serial port found. Connect the Arduino and specify "
            "/dev/ttyACM0 or /dev/ttyUSB0 explicitly."
        )
    raise RuntimeError(
        "More than one serial device found: "
        + ", ".join(candidates)
        + ". Specify the Arduino port explicitly."
    )


def request_unlock(uid, connection):
    if uid.upper() not in AUTHORIZED_UIDS:
        return False

    connection.write(b"UNLOCK\n")
    return True


def parse_args():
    parser = argparse.ArgumentParser(
        description=(
            "Authorize RFID UIDs on the Jetson and control the Arduino servo "
            "over USB serial."
        )
    )
    parser.add_argument(
        "port",
        nargs="?",
        help="Serial port, e.g. /dev/ttyACM0 (auto-detected if unique)",
    )
    parser.add_argument(
        "--baud",
        type=int,
        default=9600,
        help="Serial baud rate (default: 9600)",
    )
    parser.add_argument(
        "--db",
        default=str(DEFAULT_HISTORY_DB),
        help=f"SQLite history database (default: {DEFAULT_HISTORY_DB})",
    )
    parser.add_argument(
        "--history",
        nargs="?",
        const=20,
        type=int,
        metavar="COUNT",
        help="show the most recent access decisions and exit (default: 20)",
    )
    return parser.parse_args()


def main():
    args = parse_args()
    if args.history is not None:
        if args.history < 1:
            print("--history COUNT must be greater than zero.", file=sys.stderr)
            return 2
        try:
            initialize_history(args.db)
            print_history(args.db, args.history)
        except sqlite3.Error as error:
            print(f"Cannot read access history database {args.db}: {error}", file=sys.stderr)
            return 1
        return 0

    try:
        import serial
        from serial.tools import list_ports
    except ImportError:
        print(
            "Missing pyserial. Install it with: sudo apt install python3-serial",
            file=sys.stderr,
        )
        return 1

    try:
        port = args.port or detect_port(list_ports)
    except RuntimeError as error:
        print(str(error), file=sys.stderr)
        return 1

    try:
        initialize_history(args.db)
        with serial.Serial(port, args.baud, timeout=1) as connection:
            # Opening an Uno serial port may reset the board.
            time.sleep(2)
            connection.reset_input_buffer()
            connection.write(b"STATUS\n")
            print(
                f"Connected to {port} at {args.baud} baud. "
                "Tap an RFID card; press Ctrl+C to stop.",
                flush=True,
            )

            while True:
                raw_line = connection.readline()
                if not raw_line:
                    continue

                line = raw_line.decode("ascii", errors="replace").strip()
                uid_match = UID_LINE.fullmatch(line)
                if uid_match:
                    uid = uid_match.group(1).upper()
                    authorized = uid in AUTHORIZED_UIDS
                    record_access(args.db, uid, authorized)
                    print(f"UID: {uid}", flush=True)
                    if authorized and request_unlock(uid, connection):
                        print("Access granted; requesting unlock for 5 seconds.", flush=True)
                    else:
                        print("Access denied; lock state unchanged.", flush=True)
                    continue

                state_match = STATE_LINE.fullmatch(line)
                if state_match:
                    print(
                        f"Arduino lock state: {state_match.group(1)} "
                        "(commanded servo state)",
                        flush=True,
                    )
                elif line == "ACK:UNLOCK":
                    print("Arduino accepted UNLOCK.", flush=True)
                elif line == "ACK:LOCK":
                    print("Arduino accepted LOCK.", flush=True)
                elif line.startswith("ERROR:"):
                    print(f"Arduino error: {line}", file=sys.stderr, flush=True)
    except serial.SerialException as error:
        print(
            f"Cannot read serial port {port}: {error}. "
            "Check the port name, close Arduino Serial Monitor, and verify "
            "Jetson permissions for /dev/ttyACM* or /dev/ttyUSB*.",
            file=sys.stderr,
        )
        return 1
    except sqlite3.Error as error:
        print(
            f"Cannot write access history database {args.db}: {error}. "
            "No unlock command was sent for the current scan.",
            file=sys.stderr,
        )
        return 1
    except KeyboardInterrupt:
        print("\nStopped.")
        return 0


if __name__ == "__main__":
    raise SystemExit(main())
