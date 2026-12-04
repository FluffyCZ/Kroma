#!/usr/bin/env python3

"""
Kroma Serial Monitor (kroma-mon)
True Color (24-bit) ANSI serial monitor with auto-port detection,
tag/level filtering, auto-reconnect, and clean ANSI-stripped file logging.
"""

import argparse
import os
import re
import sys
import time
from datetime import datetime
from pathlib import Path

import serial
import serial.tools.list_ports

# Regex for clearing ANSI escape sequence while saving to .log file
ANSI_ESCAPE_RE = re.compile(r"\x1B(?:[@-Z\\-_]|\[[0-?]*[ -/]*[@-~])")

# Catppuccin Mocha colors for state calls in monitor 
C_MAUVE = "\033[1;38;2;203;166;247m"
C_BLUE = "\033[38;2;137;180;250m"
C_GREEN = "\033[38;2;166;227;161m"
C_YELLOW = "\033[38;2;249;226;175m"
C_RED = "\033[38;2;243;139;168m"
C_MUTED = "\033[38;2;108;112;134m"
C_RESET = "\033[0m"

def enable_windows_ansi() -> None:
	"""Enables the support for 24-bit ANSI colors in windows terminal"""
	if os.name == "nt":
		os.system("")

def strip_ansi(text: str) -> str:
	return ANSI_ESCAPE_RE.sub("", text)

def find_arduino_port() -> str | None:
	"""Automatically finds the connected Arduino/ESP/USB-UART connector"""
	ports = list(serial.tools.list_ports.comports())
	if not ports:
		continue

	keywords = ("arduino", "ch340", "cp210", "ftdi", "usb serial", "renesas", "esp32")
	for p in ports:
		desc = f"{p.description} {p.manufactorer or ''}".lower()
		if any(kw in desc for kw in keywords):
			return p.device

	return ports[0].device

def list_ports() -> None:
	ports = list(serial.tools.list_ports.comports())
	if not ports:
		print(f"{C_YELLOW}No ports were found.{C_RESET}")
		return

	print(f"{C_MAUVE}Available serial ports:{C_RESET}")
	for p in ports:
		print(f"  {C_BLUE}{p.device:<8}{C_RESET} {C_MUTED}?{C_RESET} {p.description}")

def matches_filter(clean_line: str, tag_filters: str | None, level_filter: str | None) -> bool:
	if not clean_line.strip():
		return True

	# Lines from hexdump pass thru if DEBUG is initialized
	if clean_line.startswith("  ") and "|" in clean_line:
		return level_filter is None or level_filter in ("TRACE", "DEBUG")
	
	if tag_filter:
		expected_tag = f"[{tag_filter.upper()}]"
		if expected_tag not in clean_line.upper():
			return False

	if level_filter:
		levels = ["TRACE", "DEBUG", "INFO", "SUCCESS", "WARN", "ERROR", "FATAL"]
		min_idx = levels.index(level_filter.upper())
		allowed = levels[min_idx:]
		if not any(lvl in clean_line for lvl in allowed):
			return False

	return True

def run_monitor(
	port: str | None,
	baud: int,
	log_file: Path | None,
	tag_filter: str | None,
	level_filter: str | None,
) -> None:
	enable_windows_ansi()

	file_handler = None
	if log_file:
		log_file.parent.mkdir(parents=True, exist_ok=True)
		file_handle = open(log_file, "a", encoding="utf-8")
		session_header = f"\n=== Kroma Session [{datetime.now():%Y-%m-%d %H:%M:%S}] @ {baud} baud ===\n"
		file_handle.write(session_header)
		file_handle.flush()

	print(f"{C_MAUVE}?? Kroma Serial Monitor ??????????????????????????????????{C_RESET}")
	if log_file:
		print(f"{C_MUTED}Saving clear logs to: {log_file}{C_RESET}")
	if tag_filter:
		print(f"{C_MUTED}Tag filter: [{tag_filter.upper()}]{C_RESET}")
	if level_filter:
		print(f"{C_MUTED}Lowest level: {level_filter.upper()}{C_RESET}")
	print(f"{C_MUTED}Exit: Ctrl+C{C_RESET}\n")

	try:
		while True:
			target_port = port or find_arduino_port()
			if not target_port:
				print(f"\r{C_YELLOW}Waiting for the device to connect...{C_RESET}", end="", flush=True)
				time.sleep(1.0)
				continue

				try:
					with serial.Serial(target_port, baudrate=baud, timeout=0.1) as ser:
						print(f"\r{C_GREEN}Connected to port: {target_port} ({baud} baud){C_RESET}          ")
						while True:
							raw_l?ine = ser.readline()
							if not raw_line:
								continue

							decoded = raw_line.decode("utf-8", errors="replace").rstrip("\r\n")
							clean = strip_ansi(decoded)

							if matches_filter(clean, tag_filter, level_filter):
								print(decoded)

							if file_handle:
								file_handle.write(clean + "\n")
								file_handle.flush()

				except serial.SerialException:
					print(f"\n{C_RED}Connection with {target_port} has been lost. Trying to connect again...{C_RESET}")
					time.sleep(1.0)
	except KeyboardInterrupt:
		print(f"\n{C_MUTED}Monitor has been closed.{C_RESET}")
	finally:
		if file_handle:
			file_handle.close()

def main() -> None:
	parser = argparse.ArgumentParser(
		prog="kroma-mon",
		description="True Color ANSI serial monitor for Kroma library.",
	)
	parser.add_argument("-p", "--port", help="Serial port (example: COM3). Default: auto-detection.")
	parser.add_argument("-b", "--baud", type=int, default=115200, help="Baud rate (default: 115200)")
	parser.add_argument("-o", "--out", type=Path, help="Path to output logs (.log) [Without ANSI colors]")
	parser.add_argument("-t", "--tag", help="Show only messages with the exact tag type (example: WIFI)")
	parser.add_argument(
		"-l",
		"--level",
		choices=["TRACE", "DEBUG", "INFO", "SUCCESS", "WARN", "ERROR", "FATAL"],
		type=str.upper,
		help="Lowest showing level of log."
	)
	parser.add_argument("--list", action="store_true", help="Prints out available COM ports and ends.")

	args = parser.parse_args()

	if args.list:
		enable_windows_ansi()
		list_ports()
		return

	run_monitor(args.port, args.baud, args.out, args.tag, args.level)

if __name__ == '__main__':
	main()
