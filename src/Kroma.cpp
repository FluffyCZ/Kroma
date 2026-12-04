#include "Kroma.h"
#include <stdio.h>
#include <string.h>

namespace kroma {
	Logger Log(Serial, Level::TRACE);

	Logger::Logger(Stream& stream, Level minLevel)
		: _stream(stream),
		_minLevel(minLevel),
		_theme(themes::CatppuccinMocha),
		_colorsEnabled(true),
		_showTimestamp(true),
		_showLocation(false) {}

	void Logger::printColor(const RGB& color, bool bold) {
		if (!_colorsEnabled) return;
		char buf[28];
		if (bold) {
			snprintf(buf, sizeof(buf), "\033[1;38;2;%u;%u;%um", color.r, color.g, color.b);
			// DEBUG
			//snprintf(buf, sizeof(buf), "\033[2;36;2;%s;%s;%sm", color.r, color.g, color.b);
		}
		else {
			snprintf(buf, sizeof(buf), "\033[38;2;%u;%u;%um", color.r, color.g, color.b);
		}
		_stream.print(buf);
	}

	void Logger::resetColor() {
		if (!_colorsEnabled) return;
		_stream.print("\033[0m");
	}

	void Logger::printTimestamp() {
		unsigned long ms = millis();
		unsigned long totalSeconds = ms / 1000;
		unsigned int hours = totalSeconds / 3600;
		unsigned int minutes = (totalSeconds % 3600) / 60;
		unsigned int seconds = totalSeconds % 60;
		unsigned int millisPart = ms % 1000;

		char buf[20];
		snprintf(buf, sizeof(buf), "%02u:%02u:%02u.%03u", hours, minutes, seconds, millisPart);

		printColor(_theme.timestamp);
		_stream.print(buf);
		_stream.print(' ');
		resetColor();
	}

	const char* Logger::levelName(Level level) const {
		switch (level) {
		case Level::TRACE:   return "TRACE  ";
		case Level::DEBUG:   return "DEBUG  ";
		case Level::INFO:    return "INFO   ";
		case Level::SUCCESS: return "SUCCESS";
		case Level::WARN:    return "WARN   ";
		case Level::ERROR:   return "ERROR  ";
		case Level::FATAL:   return "FATAL  ";
		default:             return "UNKNOWN";
		}
	}

	RGB Logger::levelColor(Level level) const {
		switch (level) {
		case Level::TRACE:   return _theme.trace;
		case Level::DEBUG:   return _theme.debug;
		case Level::INFO:    return _theme.info;
		case Level::SUCCESS: return _theme.success;
		case Level::WARN:    return _theme.warn;
		case Level::ERROR:   return _theme.error;
		case Level::FATAL:   return _theme.fatal;
		default:             return _theme.info;
		}
	}

	const char* Logger::stripPath(const char* path) {
		if (!path) return "";
		const char* slash = strrchr(path, '/');
		const char* backslash = strrchr(path, '\\');
		const char* last = (slash > backslash) ? slash : backslash;
		return last ? last + 1 : path;
	}

	void Logger::log(Level level, const char* tag, const char* file, int line, const char* fmt, ...) {
		if (level < _minLevel || level == Level::NONE) return;

		if (_showTimestamp) {
			printTimestamp();
		}

		// Log levels (bold + colors)
		RGB lvlCol = levelColor(level);
		printColor(lvlCol, true);
		_stream.print(levelName(level));
		resetColor();
		_stream.print(' ');

		// Module tag (example: [WIFI])
		if (tag && tag[0] != '\0') {
			printColor(_theme.muted);
			_stream.print('[');
			printColor(_theme.tag, true);
			_stream.print(tag);
			printColor(_theme.muted);
			_stream.print("] ");
			resetColor();
		}

		// Formatted message
		char msgBuf[KROMA_BUFFER_SIZE];
		va_list args;
		va_start(args, fmt);
		vsnprintf(msgBuf, sizeof(msgBuf), fmt, args);
		va_end(args);

		if (level >= Level::ERROR) {
			printColor(lvlCol);
			_stream.print(msgBuf);
			resetColor();
		}
		else {
			_stream.print(msgBuf);
		}

		// File and Line (automatically in ERROR/FATAL or when it's turned on)
		if (_showLocation || level >= Level::ERROR) {
			printColor(_theme.muted);
			char locBuf[64];
			snprintf(locBuf, sizeof(locBuf), " (%s:%d)", stripPath(file), line);
			_stream.print(locBuf);
			resetColor();
		}

		_stream.println();
	}

	void Logger::hexdump(const char* tag, const void* data, size_t length, size_t bytesPerLine) {
		if (Level::DEBUG < _minLevel || !data || length == 0) return;
		const uint8_t* bytes = static_cast<const uint8_t*>(data);
		log(Level::DEBUG, tag, nullptr, 0, "HexDump (%u bytes):", static_cast<unsigned int>(length));

		char lineBuf[128];
		for (size_t i = 0; i < length; i += bytesPerLine) {
			// Offset
			printColor(_theme.timestamp);
			snprintf(lineBuf, sizeof(lineBuf), "  %04X | ", static_cast<unsigned int>(i));
			_stream.print(lineBuf);

			// Hex bytes
			printColor(_theme.info);
			for (size_t j = 0; j < bytesPerLine; ++j) {
				if (i + j < length) {
					snprintf(lineBuf, sizeof(lineBuf), "%02X ", bytes[i + j]);
					_stream.print(lineBuf);
				}
				else {
					_stream.print("   ");
				}
				if (j == (bytesPerLine / 2) - 1) {
					_stream.print(' ');
				}
			}

			// ASCII showcase
			printColor(_theme.muted);
			_stream.print("| ");
			printColor(_theme.success);
			for (size_t j = 0; j < bytesPerLine && (i + j) < length; ++j) {
				uint8_t c = bytes[i + j];
				_stream.print((c >= 32 && c <= 126) ? static_cast<char>(c) : '.');
			}
			resetColor();
			_stream.println();
		}
	}

	void Logger::separator(const char* title) {
		printColor(_theme.muted);
		if (title && title[0] != '\0') {
			_stream.print("── ");
			printColor(_theme.tag, true);
			_stream.print(title);
			printColor(_theme.muted);
			_stream.println(" ──────────────────────────────");
		}
		else {
			_stream.println("────────────────────────────────────────────");
		}
		resetColor();
	}

	void Logger::pins(const char* tag, const uint8_t* pinList, size_t count) {
		if (Level::DEBUG < _minLevel || !pinList || count == 0) return;

		if (_showTimestamp) {
			printTimestamp();
		}

		printColor(levelColor(Level::DEBUG), true);
		_stream.print(levelName(Level::DEBUG));
		resetColor();
		_stream.print(' ');

		if (tag && tag[0] != '\0') {
			printColor(_theme.muted);
			_stream.print('[');
			printColor(_theme.tag, true);
			_stream.print(tag);
			printColor(_theme.muted);
			_stream.print(']');
			resetColor();
		}

		char buf[24];
		for (size_t i = 0; i < count; ++i) {
			uint8_t pin = pinList[i];
			int state = digitalRead(pin);

			printColor(_theme.info);
			snprintf(buf, sizeof(buf), "D%u:", pin);
			_stream.print(buf);

			printColor(_theme.muted);
			_stream.print('[');

			if (state == HIGH) {
				printColor(_theme.success, true);
				_stream.print("HIGH");
			}
			else {
				printColor(_theme.muted);
				_stream.print("LOW");
			}

			printColor(_theme.muted);
			_stream.print("]  ");
		}

		resetColor();
		_stream.println();
	}

	void Logger::analogPins(const char* tag, const uint8_t* pinList, size_t count, float vRef, uint8_t adcBits) {
		if (Level::DEBUG < _minLevel || !pinList || count == 0) return;

		if (_showTimestamp) {
			printTimestamp();
		}

		printColor(levelColor(Level::DEBUG), true);
		_stream.print(levelName(Level::DEBUG));
		resetColor();
		_stream.print(' ');

		if (tag && tag[0] != '\0') {
			printColor(_theme.muted);
			_stream.print('[');
			printColor(_theme.tag, true);
			_stream.print(tag);
			printColor(_theme.muted);
			_stream.print("] ");
			resetColor();
		}

		float maxVal = static_cast<float>((1UL << adcBits) - 1);
		char buf[32];

		for (size_t i = 0; i < count; ++i) {
			uint8_t pin = pinList[i];
			int raw = analogRead(pin);
			float volts = (static_cast<float>(raw) / maxVal) * vRef;

			printColor(_theme.info);
			snprintf(buf, sizeof(buf), "A%u:", static_cast<unsigned int>(i));
			_stream.print(buf);

			printColor(_theme.muted);
			_stream.print('[');

			printColor(_theme.warn);
			snprintf(buf, sizeof(buf), "%4d / %.2fV", raw, volts);
			_stream.print(buf);

			printColor(_theme.muted);
			_stream.print("]  ");
		}

		resetColor();
		_stream.println();
	}

	void Logger::bar(const char* tag, const char* label, float current, float maxVal, uint8_t width) {
		if (Level::INFO < _minLevel || maxVal <= 0.0f) return;

		if (_showTimestamp) {
			printTimestamp();
		}

		printColor(levelColor(Level::INFO), true);
		_stream.print(levelName(Level::INFO));
		resetColor();
		_stream.print(' ');

		if (tag && tag[0] != '\0') {
			printColor(_theme.muted);
			_stream.print('[');
			printColor(_theme.tag, true);
			_stream.print(tag);
			printColor(_theme.muted);
			_stream.print("] ");
			resetColor();
		}

		float ratio = current / maxVal;
		if (ratio < 0.0f) ratio = 0.0f;
		if (ratio > 1.0f) ratio = 1.0f;

		uint8_t filled = static_cast<uint8_t>(ratio * width + 0.5f);

		if (label && label[0] != '\0') {
			_stream.print(label);
			_stream.print(": ");
		}

		printColor(_theme.muted);
		_stream.print('[');

		// Dynamic colors based on fill (green -> yellow -> red)
		RGB fillCol = 
			(ratio >= 0.75f) ? _theme.success :
			(ratio >= 0.35f) ? _theme.warn : _theme.error;

		printColor(fillCol);

		for (uint8_t i = 0; i < width; ++i) {
			if (i < filled) {
				_stream.print("\xE2\x96\x88");
			}
			else {
				printColor(_theme.muted);
				_stream.print("\xE2\x96\x91");
				printColor(fillCol);
			}
		}

		printColor(_theme.muted);
		_stream.print("] ");

		char buf[40];
		snprintf(buf, sizeof(buf), "%3d%% (%.2f / %.2f)",
			static_cast<int>(ratio * 100.0f + 0.5f), current, maxVal);
		printColor(_theme.info);
		_stream.print(buf);

		resetColor();
		_stream.println();
	}

	void Logger::sparkRaw(const char* tag, const char* label, const float* values, size_t count) {
		if (Level::INFO < _minLevel || !values || count == 0) return;

		static const char* const BLOCKS[8] = {
			"\xE2\x96\x81",
			"\xE2\x96\x82",
			"\xE2\x96\x83",
			"\xE2\x96\x84",
			"\xE2\x96\x85",
			"\xE2\x96\x86",
			"\xE2\x96\x87",
			"\xE2\x96\x88"
		};

		float minVal = values[0];
		float maxVal = values[0];

		for (size_t i = 1; i < count; ++i) {
			if (values[i] < minVal) minVal = values[i];
			if (values[i] > maxVal) maxVal = values[i];
		}

		if (_showTimestamp) {
			printTimestamp();
		}

		printColor(levelColor(Level::INFO), true);
		_stream.print(levelName(Level::INFO));
		resetColor();
		_stream.print(' ');

		if (tag && tag[0] != '\0') {
			printColor(_theme.muted);
			_stream.print('[');
			printColor(_theme.tag, true);
			_stream.print(tag);
			printColor(_theme.muted);
			_stream.print("] ");
			resetColor();
		}

		char buf[48];
		if (label && label[0] != '\0') {
			_stream.print(label);
			_stream.print(": ");
		}

		snprintf(buf, sizeof(buf), "%.2f  ", values[count - 1]);
		printColor(_theme.info, true);
		_stream.print(buf);

		float span = maxVal - minVal;
		for (size_t i = 0; i < count; ++i) {
			uint8_t level = 3; // Mid height, if every value is the same
			if (span > 0.0001f) {
				float norm = (values[i] - minVal) / span;
				int idx = static_cast<int>(norm * 7.0f + 0.5f);
				if (idx < 0) idx = 0;
				if (idx > 7) idx = 7;
				level = static_cast<uint8_t>(idx);
			}
			
			// Color gradient based on the column height
			RGB col = 
				(level >= 6) ? _theme.error :
				(level >= 4) ? _theme.warn : _theme.success;
			printColor(col);
			_stream.print(BLOCKS[level]);
		}

		snprintf(buf, sizeof(buf), "  (min: %.2f, max: %.2f)", minVal, maxVal);
		printColor(_theme.muted);
		_stream.print(buf);

		resetColor();
		_stream.println();
	}

	ScopedBench::ScopedBench(const char* tag, const char* label, const char* file, int line)
		: _tag(tag), _label(label), _file(file), _line(line), _startMicros(micros()) {}

	ScopedBench::~ScopedBench() {
		unsigned long elapsed = micros() - _startMicros;
		if (elapsed >= 1000) {
			Log.log(Level::TRACE, _tag, _file, _line, "[BENCH] %s -> %.2f ms (%lu us)",
				_label, elapsed / 1000.0, elapsed);
		}
		else {
			Log.log(Level::TRACE, _tag, _file, _line, "[BENCH] %s -> %lu us",
				_label, elapsed);
		}
	}
}