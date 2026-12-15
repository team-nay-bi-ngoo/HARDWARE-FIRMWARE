# RFID to Arduino to Jetson

This sketch reads a card UID with an MFRC522 reader and sends it to the Jetson
through the Arduino USB serial connection. The Arduino does not authorize the
UID or control a lock in this sketch; the Jetson is responsible for checking it.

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

The MFRC522 uses 3.3 V. Check signal-level compatibility before connecting it
to a 5 V Arduino Uno; level-shift Arduino outputs to the reader as required by
the module.

## Arduino IDE

1. Install the `MFRC522` library using Library Manager.
2. Open `RFID_to_Arudino_to_Jetson.ino`.
3. Select Arduino Uno and the correct port, then upload.
4. Connect the Arduino USB serial port to the Jetson.

## Serial protocol

The Arduino sends one newline-terminated ASCII line per detected card:

```text
UID:12AB34CD
```

The UID is uppercase hexadecimal with no separators. UID length may vary by
card. Configure the Jetson serial reader to **9600 baud** and parse complete
lines beginning with `UID:`. Startup messages are intentionally omitted so
they do not interfere with the protocol.

This sketch only transports the UID. It does not read the card's stored
application data, authenticate the card, or operate the servo.
