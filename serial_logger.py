
import argparse
import csv
import threading
import time
from pathlib import Path

import serial
from serial.tools import list_ports


# ==========================================
# CONFIGURATION
# ==========================================

BASE_DIR = Path(__file__).resolve().parent
RESULTS_DIR = BASE_DIR / "results"

BAUD_RATE = 9600

CSV_FILES = {
    "GRASP": RESULTS_DIR / "grasp_tests.csv",
    "HOLDING_FORCE": RESULTS_DIR / "holding_force_tests.csv",
}

MARKERS = {
    "CSV_HEADER_GRASP": ("GRASP", True),
    "CSV_GRASP": ("GRASP", False),
    "CSV_HEADER_HOLDING_FORCE": ("HOLDING_FORCE", True),
    "CSV_HOLDING_FORCE": ("HOLDING_FORCE", False),
}


# ==========================================
# SERIAL PORT SELECTION
# ==========================================

def select_port():
    ports = list(list_ports.comports())

    if not ports:
        print("No serial devices detected.")
        return None

    print("\nAvailable serial ports:")

    for index, port in enumerate(ports, start=1):
        print(f"{index}. {port.device} - {port.description}")

    while True:
        try:
            choice = int(input("Select serial port: "))

            if 1 <= choice <= len(ports):
                return ports[choice - 1].device

        except ValueError:
            pass

        print("Invalid selection.")


# ==========================================
# CSV STORAGE
# ==========================================

def save_csv_line(test_type, line, is_header):
    RESULTS_DIR.mkdir(parents=True, exist_ok=True)

    file_path = CSV_FILES[test_type]

    row = next(csv.reader([line], strict=True))

    file_exists = (
        file_path.exists()
        and file_path.stat().st_size > 0
    )

    if file_exists:
        with file_path.open(
            "r", newline="", encoding="utf-8"
        ) as file:
            existing_header = next(csv.reader(file))

    if is_header:
        if file_exists:
            if row != existing_header:
                raise ValueError(
                    f"Header mismatch in {file_path.name}"
                )
            return

        with file_path.open(
            "w", newline="", encoding="utf-8"
        ) as file:
            csv.writer(file).writerow(row)

        print(f"[CSV header saved: {file_path.name}]")
        return

    if not file_exists:
        raise ValueError(
            f"Missing CSV header in {file_path.name}"
        )

    if len(row) != len(existing_header):
        raise ValueError(
            f"Incorrect column count in {file_path.name}"
        )

    with file_path.open(
        "a", newline="", encoding="utf-8"
    ) as file:
        csv.writer(file).writerow(row)

    print(f"[Trial saved: {file_path.name}]")


# ==========================================
# SERIAL RECEIVER
# ==========================================

def receive_serial(connection, stop_event):
    pending_marker = None
    buffer = bytearray()

    while not stop_event.is_set():
        try:
            data = connection.read(
                connection.in_waiting or 1
            )

            if not data:
                continue

            buffer.extend(data)

            while b"\n" in buffer:
                raw_line, _, remainder = buffer.partition(b"\n")
                buffer = bytearray(remainder)

                line = raw_line.decode(
                    "utf-8", errors="replace"
                ).rstrip("\r")

                print(line, flush=True)

                if line in MARKERS:
                    pending_marker = MARKERS[line]
                    continue

                if pending_marker is not None:
                    test_type, is_header = pending_marker

                    try:
                        save_csv_line(
                            test_type,
                            line,
                            is_header
                        )

                    except (OSError, ValueError, csv.Error) as error:
                        print(f"[CSV ERROR: {error}]")
                        print(f"[Unsaved row: {line}]")

                    pending_marker = None

        except (serial.SerialException, OSError) as error:
            print(f"\nSerial connection error: {error}")
            stop_event.set()
            break


# ==========================================
# MAIN PROGRAM
# ==========================================

def main():
    parser = argparse.ArgumentParser(
        description="Arduino gripper experimental logger"
    )

    parser.add_argument(
        "--port",
        help="Serial port, for example COM3"
    )

    parser.add_argument(
        "--list",
        action="store_true",
        help="List available serial ports"
    )

    args = parser.parse_args()

    if args.list:
        ports = list(list_ports.comports())

        if not ports:
            print("No serial devices detected.")

        for port in ports:
            print(f"{port.device}: {port.description}")

        return

    port = args.port or select_port()

    if port is None:
        return

    stop_event = threading.Event()

    try:
        connection = serial.Serial(
            port=port,
            baudrate=BAUD_RATE,
            timeout=0.1,
            write_timeout=1
        )

    except serial.SerialException as error:
        print(f"Could not open serial port: {error}")
        return

    print("\nConnected to Arduino.")
    print(f"Port: {port}")
    print(f"Baud rate: {BAUD_RATE}")
    print(f"Results directory: {RESULTS_DIR}")
    print("Type commands and press ENTER.")
    print("Type /quit to disconnect the logger.\n")

    receiver = threading.Thread(
        target=receive_serial,
        args=(connection, stop_event),
        daemon=True
    )

    receiver.start()

    try:
        # Allow the Arduino to complete its startup.
        time.sleep(2)

        while not stop_event.is_set():
            command = input()

            if command.lower() == "/quit":
                break

            connection.write(
                (command + "\n").encode("utf-8")
            )

    except (KeyboardInterrupt, EOFError):
        print("\nLogger interrupted.")

    except (serial.SerialException, OSError) as error:
        print(f"\nSerial connection error: {error}")

    finally:
        stop_event.set()
        receiver.join(timeout=2)
        connection.close()

        print("\nSerial connection closed.")
        print("Previously saved experimental data retained.")


if __name__ == "__main__":
    main()
