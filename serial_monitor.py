#!/usr/bin/env python3
"""
serial_monitor.py — optional PC-side test utility for the Smart Home project.

Prints telemetry from the ATmega328P and lets you type commands (H, A, D, U,
L, R, S, B). Requires pyserial:  pip install pyserial

Usage:  python serial_monitor.py COM3          (Windows)
        python serial_monitor.py /dev/ttyACM0  (Linux/macOS)
"""
import argparse
import sys
import time

try:
    import serial
except ImportError:
    sys.exit("pyserial not installed. Run: pip install pyserial")

COMMANDS = {"H", "A", "D", "U", "L", "R", "S", "B"}


def main() -> None:
    parser = argparse.ArgumentParser(description="Smart Home serial monitor")
    parser.add_argument("port", help="Serial port, e.g. COM3 or /dev/ttyACM0")
    parser.add_argument("-b", "--baud", type=int, default=9600, help="Baud rate")
    args = parser.parse_args()

    with serial.Serial(args.port, args.baud, timeout=0.2) as ser:
        time.sleep(2.0)  # allow the ATmega to reset after opening the port
        ser.reset_input_buffer()
        print(f"Connected to {args.port} @ {args.baud}. Commands: {''.join(sorted(COMMANDS))}")
        print("Type a command and press Enter (Ctrl+C to quit).\n")

        while True:
            while ser.in_waiting:
                line = ser.readline().decode("utf-8", errors="replace").rstrip("\r\n")
                if line:
                    print(line)
            try:
                text = input("> ").strip().upper()
            except (EOFError, KeyboardInterrupt):
                print("\nExiting.")
                break
            if not text:
                continue
            if text[0] not in COMMANDS:
                print(f"Unknown command: {text}")
                continue
            ser.write((text[0] + "\n").encode("ascii"))


if __name__ == "__main__":
    main()
