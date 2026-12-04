# Kroma

**True Color (24-bit RGB) ANSI structured logger, hardware inspector, and profiler for Arduino and ESP microcontrollers.**

Kroma brings modern, color-coded terminal diagnostics to embedded C++ without dynamic heap allocations (`String`) or runtime overhead in release builds. Built with C++17 `constexpr` HEX-to-RGB color parsing, module tags, hex-dumps, variable type deduction, GPIO dashboards, live Unicode sparklines, and a companion Python CLI serial monitor.

---

## Key Features

- **24-bit True Color ANSI Output:** Compile-time (`constexpr`) HEX color parser (`#cba6f7` -> `\033[38;2;R;G;Bm`) with built-in **Catppuccin Mocha** and **Dracula** themes.
- **Zero Heap Fragmentation:** Uses static stack buffers (`vsnprintf`) instead of `String` concatenations—safe for long-running microcontroller firmware.
- **Structured & Filterable Logs:** 7 severity levels (`TRACE`, `DEBUG`, `INFO`, `SUCCESS`, `WARN`, `ERROR`, `FATAL`), millisecond timestamps, module tags (`[WIFI]`, `[ADC]`), and automatic `file:line` context on errors.
- **Hardware & Memory Diagnostics:**
  - `KROMA_HEXDUMP` — Formatted offset + hex + ASCII byte inspector for binary frames and sensor buffers.
  - `KROMA_WATCH` — Automatic variable name, C++ type deduction (`int`, `float`, `bool`, `str`, `ptr`), and value printer.
  - `KROMA_PINS` & `KROMA_APINS` — Compact one-line digital (`HIGH`/`LOW`) and analog (`raw / voltage`) GPIO dashboard.
  - `KROMA_BAR` & `KROMA_SPARK` — Color-coded progress bars and Unicode sparkline trend charts (`▁▂▃▄▅▆▇█`) backed by a zero-allocation `kroma::Sparkline<N>` circular buffer.
  - `KROMA_BENCH` — RAII scoped execution timer measuring block duration in microseconds (`µs` / `ms`).
  - `KROMA_EVERY` — Non-blocking rate limiter for clean logging inside fast `loop()` cycles.
  - `KROMA_ASSERT` — Runtime assertion check with automatic `FATAL` diagnostics.
- **Zero-Overhead Release Mode:** Defining `#define KROMA_DISABLE` before including `<Kroma.h>` strips all logging calls at compile time (`0 B` Flash, `0` CPU cycles).
- **Companion Serial Monitor (`kroma-mon.py`):** Auto-detects COM ports, renders 24-bit ANSI colors natively on Windows/Linux/macOS, filters by tag/level, and saves clean ANSI-stripped `.log` files.

---

## Installation

### Arduino IDE
1. Download this repository as a `.zip` file (**Code -> Download ZIP**).
2. In Arduino IDE, go to **Sketch -> Include Library -> Add .ZIP Library...** and select the downloaded archive.
3. Include it in your sketch via `#include <Kroma.h>` (or check **File -> Examples -> Kroma**).

### PlatformIO
Add Kroma directly to your `platformio.ini`:

```ini
[env:uno_r4_wifi]
platform = renesas-ra
board = uno_r4_wifi
framework = arduino
monitor_speed = 115200
monitor_raw = yes ; Required for ANSI True Color rendering in PlatformIO Monitor
lib_deps =
    [https://github.com/FluffyCZ/Kroma.git](https://github.com/FluffyCZ/Kroma.git)
```

---

## Quick Start

```cpp
#include <Kroma.h>

kroma::Sparkline<12> tempHistory;

void readSensors() {
    KROMA_BENCH("SENSOR", "ReadAnalogBatch");

    int rawAdc = analogRead(A0);
    float voltage = (rawAdc / 1023.0f) * 5.0f;

    KROMA_WATCH("ADC", rawAdc);
    KROMA_WATCH("ADC", voltage);
    KROMA_PINS("GPIO", 2, 3, 4, 5);
    KROMA_BAR("BATT", "Cell Voltage", 1.38f, 1.50f);

    tempHistory.push(23.6f);
    KROMA_SPARK("TEMP", "DS18B20", tempHistory);
}

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        delay(10);
    }

    KROMA_SEP("KROMA v1.1.0 - SYSTEM BOOT");
    KROMA_TRACE("BOOT", "Checking peripherals...");
    KROMA_INFO("WIFI", "Connecting to AP '%s' (channel %d)", "Lab_IoT", 6);
    KROMA_SUCCESS("WIFI", "Connected! IP: %s | RSSI: %d dBm", "192.168.1.42", -54);
    KROMA_WARN("TEMP", "DS18B20 temperature approaching threshold: %.1f C", 76.4f);

    uint8_t frame[] = {0x7E, 0x01, 0x08, 'K', 'R', 'O', 'M', 'A', 0xFF, 0x1B};
    KROMA_HEXDUMP("PROTO", frame, sizeof(frame));
}

void loop() {
    // Executes safely once every 2000 ms without flooding Serial
    KROMA_EVERY(2000, {
        readSensors();
    });
}
```

### Terminal Output Example

```text
── KROMA v1.1.0 - SYSTEM BOOT ──────────────────────────────
00:00:00.001 TRACE   [BOOT] Checking peripherals...
00:00:00.002 INFO    [WIFI] Connecting to AP 'Lab_IoT' (channel 6)
00:00:00.003 SUCCESS [WIFI] Connected! IP: 192.168.1.42 | RSSI: -54 dBm
00:00:00.004 WARN    [TEMP] DS18B20 temperature approaching threshold: 76.4 C
00:00:00.005 DEBUG   [PROTO] HexDump (10 bytes):
  0000 | 7E 01 08 4B 52 4F 4D 41  FF 1B                   | ~..KROMA..
00:00:02.000 DEBUG   [ADC] rawAdc (int) = 432
00:00:02.001 DEBUG   [ADC] voltage (float) = 2.1114
00:00:02.002 DEBUG   [GPIO] D2:[HIGH]  D3:[LOW ]  D4:[HIGH]  D5:[LOW ]
00:00:02.003 INFO    [BATT] Cell Voltage: [███████████████░]  92% (1.38 / 1.50)
00:00:02.004 INFO    [TEMP] DS18B20: 23.60  ▁▂▃▄▅▇█▇▅▄▃▅  (min: 21.20, max: 25.30)
00:00:02.005 TRACE   [SENSOR] [BENCH] ReadAnalogBatch -> 2.14 ms (2140 us)
```

---

## Macro Reference

### Standard Logging
| Macro | Description |
| :--- | :--- |
| `KROMA_TRACE(tag, fmt, ...)` | Verbose execution trace log (`TRACE`). |
| `KROMA_DEBUG(tag, fmt, ...)` | General debugging diagnostic (`DEBUG`). |
| `KROMA_INFO(tag, fmt, ...)` | Standard operational status (`INFO`). |
| `KROMA_SUCCESS(tag, fmt, ...)` | Positive completion/connection milestone (`SUCCESS`). |
| `KROMA_WARN(tag, fmt, ...)` | Non-critical anomaly or threshold warning (`WARN`). |
| `KROMA_ERROR(tag, fmt, ...)` | Recoverable error; automatically appends `(file:line)` (`ERROR`). |
| `KROMA_FATAL(tag, fmt, ...)` | Critical failure; automatically appends `(file:line)` (`FATAL`). |
| `KROMA_SEP(title)` | Prints a visual horizontal divider line with an optional title. |

### Diagnostics & Hardware Tools
| Macro | Description |
| :--- | :--- |
| `KROMA_HEXDUMP(tag, ptr, len)` | Dumps `len` bytes from `ptr` in formatted 16-byte rows (offset, hex, ASCII). |
| `KROMA_WATCH(tag, var)` | Prints variable expression, deduced type, and formatted value. |
| `KROMA_PINS(tag, p1, p2, ...)` | Reads digital pins via `digitalRead()` and renders color-coded `HIGH`/`LOW` badges. |
| `KROMA_APINS(tag, a0, a1, ...)` | Reads analog pins via `analogRead()` and displays raw values alongside voltage. |
| `KROMA_BAR(tag, label, cur, max)` | Renders a dynamic color-coded progress bar with percentage and `cur / max` values. |
| `KROMA_SPARK(tag, label, series)` | Plots a Unicode sparkline trend chart (`▁`–`█`) with `min`/`max` bounds from a `Sparkline<N>`. |
| `KROMA_BENCH(tag, label)` | RAII scoped timer—logs elapsed microseconds when leaving the current `{}` block. |
| `KROMA_EVERY(ms, codeBlock)` | Throttles execution of `codeBlock` to at most once every `ms` milliseconds. |
| `KROMA_ASSERT(tag, cond, fmt, ...)` | Logs a `FATAL` error with the failed expression if `cond` evaluates to `false`. |

---

## Configuration & Customization

### Runtime Logger Controls

```cpp
// Filter out logs below WARN level
kroma::Log.setLevel(kroma::Level::WARN);

// Switch color theme (CatppuccinMocha is default)
kroma::Log.setTheme(kroma::themes::Dracula);

// Toggle formatting elements
kroma::Log.setTimestampEnabled(true);
kroma::Log.setSourceLocationEnabled(true); // Show (file:line) on all levels
kroma::Log.setColorsEnabled(false);        // Plain ASCII output
```

### Custom Color Themes
Define your own 24-bit RGB theme at compile time using HEX strings:

```cpp
constexpr kroma::Theme NordTheme = {
    kroma::RGB::fromHex("#4c566a"), // timestamp
    kroma::RGB::fromHex("#88c0d0"), // tag
    kroma::RGB::fromHex("#d8dee9"), // trace
    kroma::RGB::fromHex("#81a1c1"), // debug
    kroma::RGB::fromHex("#8fbcbb"), // info
    kroma::RGB::fromHex("#a3be8c"), // success
    kroma::RGB::fromHex("#ebcb8b"), // warn
    kroma::RGB::fromHex("#bf616a"), // error
    kroma::RGB::fromHex("#b48ead"), // fatal
    kroma::RGB::fromHex("#434c5e")  // muted
};

kroma::Log.setTheme(NordTheme);
```

### Compile-Time Flags
Define these macros **before** `#include <Kroma.h>`:
- `#define KROMA_BUFFER_SIZE 512` — Adjust internal `vsnprintf` formatting buffer size (default: `256` bytes).
- `#define KROMA_DISABLE` — Completely removes all Kroma macro calls from the compiled binary.

---

## Companion CLI Monitor (`kroma-mon.py`)

The default Arduino IDE Serial Monitor does not parse ANSI escape sequences. Use the included Python CLI monitor in `tools/` for full True Color rendering in Windows Terminal, auto-reconnect on board reset, and clean log file recording.

### Setup

```bash
pip install -r tools/requirements.txt
```

### Usage

```bash
# Auto-detect board and open True Color monitor at 115200 baud
python tools/kroma-mon.py

# Specify COM port, baud rate, and save clean (ANSI-stripped) logs to file
python tools/kroma-mon.py -p COM3 -b 115200 -o logs/session.log

# Filter live output by module tag or minimum severity level
python tools/kroma-mon.py -t WIFI -l WARN

# List all available serial ports
python tools/kroma-mon.py --list
```

---

## Repository Structure

```text
Kroma/
├── src/
│   ├── Kroma.h                 # Core API, constexpr HEX parser, templates & macros
│   └── Kroma.cpp               # Formatter, hexdump, GPIO dashboard, charts & profiler
├── examples/
│   ├── BasicLogging/           # Standard log levels & themes
│   ├── HexDump/                # Binary packet inspection
│   ├── AdvancedFeatures/       # KROMA_WATCH, KROMA_PINS, KROMA_BENCH & KROMA_EVERY
│   └── TelemetryCharts/        # KROMA_BAR & live KROMA_SPARK circular buffer charts
├── tools/
│   ├── kroma-mon.py            # True Color CLI serial monitor & log stripper
│   └── requirements.txt        # Python dependencies (pyserial)
├── library.properties          # Arduino Library Manager metadata
├── library.json                # PlatformIO Registry metadata
└── README.md
```

---

## License

MIT License — see [LICENSE](LICENSE) for details.

---
Created by FluffyCZ <3