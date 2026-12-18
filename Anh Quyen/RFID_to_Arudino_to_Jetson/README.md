# RFID to Arduino to Jetson

This project reads a card UID with an MFRC522 reader and sends it to the Jetson
through USB serial. The Jetson checks the UID allowlist and requests an unlock
only for an authorized card. The Arduino drives the servo and independently
returns it to the locked angle after five seconds, even if the Jetson process
stops after sending the command.

## Hardware

The sketch assumes an Arduino Uno and an MFRC522 module:

| MFRC522 | Arduino Uno |
|---|---:|
| SDA / SS | D10 |
| SCK | D13 |
| MOSI | D11 |
| MISO | D12 |
| RST | D9 |
| 3.3V | 3.3V |
| GND | GND |
| IRQ | Not connected |

The servo signal is connected to Arduino D6. Power the servo from a suitable
regulated supply sized for its stall current, not from the Arduino 3.3 V output.
Connect the servo supply ground and Arduino ground together. Keep the RC522 at
3.3 V and use appropriate level shifting on Arduino-to-RC522 signals.

The MFRC522 uses 3.3 V. Check signal-level compatibility before connecting it
to a 5 V Arduino Uno; level-shift Arduino outputs to the reader as required by
the module.

## Arduino IDE

1. Install the `MFRC522` library using Library Manager.
2. Open `RFID_to_Arudino_to_Jetson.ino`.
3. Select Arduino Uno and the correct port, then upload.
4. Connect the Arduino USB serial port to the Jetson.

## Serial protocol

All serial communication uses 9600 baud, newline-terminated ASCII lines. The
Arduino sends one UID line per detected card:

```text
UID:12AB34CD
```

The UID is uppercase hexadecimal with no separators. UID length may vary by
card. Jetson checks the UID against the three authorized UIDs configured in
`read_rfid_uid.py`. It sends `UNLOCK` only after a match. The Arduino accepts
these commands:

| Jetson command | Arduino response/action |
|---|---|
| `UNLOCK` | Servo moves to 90 degrees; responds `ACK:UNLOCK` and `STATE:UNLOCKED`; returns to 0 degrees after 5 seconds and reports `STATE:LOCKED`. A new authorized scan restarts the 5-second timer. |
| `LOCK` | Immediately commands 0 degrees and reports `ACK:LOCK` and `STATE:LOCKED`. |
| `STATUS` | Reports the current commanded state as `STATE:LOCKED` or `STATE:UNLOCKED`. |

The Jetson displays state reports from the Arduino; the Arduino is authoritative
for the servo command and timeout. These messages confirm the commanded servo
position, not that the physical door or latch has moved. Physical position
feedback requires a separate limit switch or sensor.

The Jetson does not send an unlock command for unknown or malformed UIDs. Keep
authorization decisions on the Jetson; do not treat printing a UID as a
successful verification.

## Access history

For each correctly formatted UID received, the Jetson saves a local-time
timestamp, UID, and `AUTHORIZED` or `DENIED` decision in an SQLite database at
`~/.local/share/smart_lock/access_history.db` by default. It records an access
decision/attempt, not proof that a person physically entered or exited; that
would require a door contact or other entry sensor. If the history database
cannot be written, the program reports the error and does not send an unlock
command for that scan.

Show the most recent 20 records without connecting to the Arduino:

```bash
python3 read_rfid_uid.py --history
```

Choose how many records to display, or use a different database path:

```bash
python3 read_rfid_uid.py --history 50
python3 read_rfid_uid.py --history 50 --db /home/jetson/smart_lock_history.db
```

When running the live reader, use `--db` to select the database path if needed.
The program creates the database directory if needed. Keep the database on
storage with appropriate access permissions because it contains RFID
identifiers and access records.

Run the host-side authorization tests with:

```bash
python3 -m unittest test_read_rfid_uid.py
```

## Read UIDs on the Jetson

Install pySerial:

```bash
sudo apt update
sudo apt install python3-serial
```

Close Arduino Serial Monitor (only one program can use the serial port at a
time), connect the Arduino to the Jetson, then run:

```bash
python3 read_rfid_uid.py
```

The script auto-detects a single `/dev/ttyACM*` or `/dev/ttyUSB*` device. If
there is more than one, specify the Arduino port:

```bash
python3 read_rfid_uid.py /dev/ttyACM0
```

Tap one of the authorized cards to request a five-second unlock. The Jetson
terminal displays the received UID and the Arduino-reported state. If access
to the serial device is denied, add the current user to the `dialout` group
and log out and back in:

```bash
sudo usermod -a -G dialout "$USER"
```
