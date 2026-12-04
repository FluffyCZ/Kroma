#pragma once

#include <Arduino.h>
#include <stdarg.h>
#include <stdint.h>
#include <type_traits>

#ifndef KROMA_BUFFER_SIZE
#define KROMA_BUFFER_SIZE 256
#endif

namespace kroma {
	enum class Level : uint8_t {
		TRACE = 0,
		DEBUG = 1,
		INFO = 2,
		SUCCESS = 3,
		WARN = 4,
		ERROR = 5,
		FATAL = 6,
		NONE = 7
		// MSG?
		// MSG = 8
	};

	struct RGB {
		uint8_t r;
		uint8_t g;
		uint8_t b;

		constexpr RGB(uint8_t red, uint8_t green, uint8_t blue) : r(red), g(green), b(blue) {}

		// Compile-time parser for HEX strings type "#cba6f7" or "cba6f7"
		static constexpr uint8_t hexCharToInt(char c) {
			return (c >= '0' && c <= '9') ? (c - '0') :
				(c >= 'a' && c <= 'f') ? (c - 'a' + 10) :
				(c >= 'A' && c <= 'F') ? (c - 'A' + 10) : 0;
		}

		static constexpr RGB fromHex(const char* hex) {
			const char* p = (hex[0] == '#') ? hex + 1 : hex;
			return RGB(
				(hexCharToInt(p[0]) << 4) | hexCharToInt(p[1]),
				(hexCharToInt(p[2]) << 4) | hexCharToInt(p[3]),
				(hexCharToInt(p[4]) << 4) | hexCharToInt(p[5])
			);
		}
	};

	struct Theme {
		RGB timestamp;
		RGB tag;
		RGB trace;
		RGB debug;
		RGB info;
		RGB success;
		RGB warn;
		RGB error;
		RGB fatal;
		RGB muted;
	};

	namespace themes {
		// Catppuccin Mocha Palette
		constexpr Theme CatppuccinMocha = {
				RGB::fromHex("#6c7086"), // timestamp (Overlay0)
				RGB::fromHex("#cba6f7"), // tag (Mauve)
				RGB::fromHex("#9399b2"), // trace (Overlay2)
				RGB::fromHex("#89b4fa"), // debug (Blue)
				RGB::fromHex("#89dceb"), // info (Sky)
				RGB::fromHex("#a6e3a1"), // success (Green)
				RGB::fromHex("#f9e2af"), // warn (Yellow)
				RGB::fromHex("#f38ba8"), // error (Red)
				RGB::fromHex("#eba0ac"), // fatal (Maroon)
				RGB::fromHex("#585b70")  // muted (Surface2)
		};

		constexpr Theme Dracula = {
			RGB::fromHex("#6272a4"),
			RGB::fromHex("#bd93f9"),
			RGB::fromHex("#f8f8f2"),
			RGB::fromHex("#8be9fd"),
			RGB::fromHex("#8be9fd"),
			RGB::fromHex("#50fa7b"),
			RGB::fromHex("#f1fa8c"),
			RGB::fromHex("#ff5555"),
			RGB::fromHex("#ff79c6"),
			RGB::fromHex("#44475a")
		};
	}

	template <size_t Capacity = 16>
	class Sparkline {
	public:
		static_assert(Capacity > 0, "Sparkline capacity must be greater than 0");

		Sparkline() : _count(0), _head(0) {}

		void push(float value) {
			_data[_head] = value;
			_head = (_head + 1) % Capacity;
			if (_count < Capacity) {
				++_count;
			}
		}

		void clear() {
			_count = 0;
			_head = 0;
		}

		size_t size() const { return _count; }
		size_t capacity() const { return Capacity; }

		// Returns in chronological way (0 = oldest, size()-1 = newest)
		float at(size_t index) const {
			if (index >= _count) return 0.0f;
			size_t start = (_count < Capacity) ? 0 : _head;
			return _data[(start + index) % Capacity];
		}

		float latest() const {
			return (_count == 0) ? 0.0f : at(_count - 1);
		}

	private:
		float _data[Capacity];
		size_t _count;
		size_t _head;
	};

	class Logger {
	public:
		explicit Logger(Stream& stream = Serial, Level minLevel = Level::TRACE);

		void setLevel(Level level) { _minLevel = level; }
		Level getLevel() const { return _minLevel; }

		void setTheme(const Theme& theme) { _theme = theme; }
		void setColorsEnabled(bool enabled) { _colorsEnabled = enabled; }
		void setTimestampEnabled(bool enabled) { _showTimestamp = enabled; }
		void setSourceLocationEnabled(bool enabled) { _showLocation = enabled; }

		void log(Level level, const char* tag, const char* file, int line, const char* fmt, ...);
		void hexdump(const char* tag, const void* data, size_t length, size_t bytesPerLine = 16);
		void separator(const char* title = nullptr);
		template <typename T>
		void watch(const char* tag, const char* expr, const T& value, const char* file, int line) {
			if (Level::DEBUG < _minLevel) return;

			using CleanT = typename std::remove_cv<typename std::remove_reference<T>::type>::type;

			if constexpr (std::is_same<CleanT, bool>::value) {
				log(Level::DEBUG, tag, file, line, "%s (bool) = %s", expr, value ? "true" : "false");
			}
			else if constexpr (std::is_floating_point<CleanT>::value) {
				log(Level::DEBUG, tag, file, line, "%s (float) = %.4f", expr, static_cast<double>(value));
			}
			else if constexpr (std::is_integral<CleanT>::value && std::is_signed<CleanT>::value) {
				log(Level::DEBUG, tag, file, line, "%s (int) = %ld", expr, static_cast<long>(value));
			}
			else if constexpr (std::is_integral<CleanT>::value && std::is_unsigned<CleanT>::value) {
				log(Level::DEBUG, tag, file, line, "%s (uint) = %lu", expr, static_cast<unsigned long>(value));
			}
			else if constexpr (std::is_convertible<CleanT, const char*>::value) {
				const char* str = static_cast<const char*>(value);
				log(Level::DEBUG, tag, file, line, "%s (str) = \"%s\"", expr, str ? str : "nullptr");
			}
			else if constexpr (std::is_pointer<CleanT>::value) {
				log(Level::DEBUG, tag, file, line, "%s (ptr) = 0x%p", expr, static_cast<const void*>(value));
			}
			else {
				log(Level::DEBUG, tag, file, line, "%s (object @ 0x%p)", expr, static_cast<const void*>(&value));
			}
		}
		void pins(const char* tag, const uint8_t* pinList, size_t count);
		void analogPins(const char* tag, const uint8_t* pinList, size_t count, float vRef = 5.0f, uint8_t adcBits = 10);
		void bar(const char* tag, const char* label, float current, float maxVal, uint8_t width = 16);
		void sparkRaw(const char* tag, const char* label, const float* values, size_t count);

		template <size_t Capacity>
		void spark(const char* tag, const char* label, const Sparkline<Capacity>& series) {
			if (Level::INFO < _minLevel || series.size() == 0) return;
			float ordered[Capacity];
			for (size_t i = 0; i < series.size(); ++i) {
				ordered[i] = series.at(i);
			}
			sparkRaw(tag, label, ordered, series.size());
		}

	private:
		Stream& _stream;
		Level _minLevel;
		Theme _theme;
		bool _colorsEnabled;
		bool _showTimestamp;
		bool _showLocation;

		void printColor(const RGB& color, bool bold = false);
		void resetColor();
		void printTimestamp();
		const char* levelName(Level level) const;
		RGB levelColor(Level level) const;
		static const char* stripPath(const char* path);
	};

	extern Logger Log;

	class ScopedBench {
	public:
		ScopedBench(const char* tag, const char* label, const char* file, int line);
		~ScopedBench();

	private:
		const char* _tag;
		const char* _label;
		const char* _file;
		int _line;
		unsigned long _startMicros;
	};
}

#ifndef KROMA_DISABLE
	#define KROMA_TRACE(tag, fmt, ...)   kroma::Log.log(kroma::Level::TRACE,   tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_DEBUG(tag, fmt, ...)   kroma::Log.log(kroma::Level::DEBUG,   tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_INFO(tag, fmt, ...)    kroma::Log.log(kroma::Level::INFO,    tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_SUCCESS(tag, fmt, ...) kroma::Log.log(kroma::Level::SUCCESS, tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_WARN(tag, fmt, ...)    kroma::Log.log(kroma::Level::WARN,    tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_ERROR(tag, fmt, ...)   kroma::Log.log(kroma::Level::ERROR,   tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_FATAL(tag, fmt, ...)   kroma::Log.log(kroma::Level::FATAL,   tag, __FILE__, __LINE__, fmt, ##__VA_ARGS__)
	#define KROMA_HEXDUMP(tag, ptr, len) kroma::Log.hexdump(tag, ptr, len)
	#define KROMA_SEP(...)               kroma::Log.separator(__VA_ARGS__)
	#define KROMA_WATCH(tag, var)		 kroma::Log.watch(tag, #var, (var), __FILE__, __LINE__)
	#define KROMA_PINS(tag, ...)         do { const uint8_t _p[] = {__VA_ARGS__}; kroma::Log.pins(tag, _p, sizeof(_p)); } while(0)
	#define KROMA_APINS(tag, ...)        do { const uint8_t _p[] = {__VA_ARGS__}; kroma::Log.analogPins(tag, _p, sizeof(_p)); } while(0)
	#define KROMA_BENCH(tag, label) \
        kroma::ScopedBench KROMA_CONCAT(_kroma_bench_, __LINE__)(tag, label, __FILE__, __LINE__)

	#define KROMA_EVERY(intervalMs, stmt) \
        do { \
            static unsigned long KROMA_CONCAT(_kroma_last_, __LINE__) = 0; \
            unsigned long KROMA_CONCAT(_kroma_now_, __LINE__) = millis(); \
            if (KROMA_CONCAT(_kroma_now_, __LINE__) - KROMA_CONCAT(_kroma_last_, __LINE__) >= (intervalMs)) { \
                KROMA_CONCAT(_kroma_last_, __LINE__) = KROMA_CONCAT(_kroma_now_, __LINE__); \
                stmt; \
            } \
        } while (0)

	#define KROMA_ASSERT(tag, cond, fmt, ...) \
        do { \
            if (!(cond)) { \
                kroma::Log.log(kroma::Level::FATAL, tag, __FILE__, __LINE__, \
                    "Assertion failed (" #cond "): " fmt, ##__VA_ARGS__); \
            } \
        } while (0)
	#define KROMA_BAR(tag, label, cur, maxVal)	kroma::Log.bar(tag, label, (cur), (maxVal))
	#define KROMA_SPARK(tag, label, series)		kroma::Log.spark(tag, label, (series))
#else
	#define KROMA_TRACE(tag, fmt, ...)   ((void)0)
	#define KROMA_DEBUG(tag, fmt, ...)   ((void)0)
	#define KROMA_INFO(tag, fmt, ...)    ((void)0)
	#define KROMA_SUCCESS(tag, fmt, ...) ((void)0)
	#define KROMA_WARN(tag, fmt, ...)    ((void)0)
	#define KROMA_ERROR(tag, fmt, ...)   ((void)0)
	#define KROMA_FATAL(tag, fmt, ...)   ((void)0)
	#define KROMA_HEXDUMP(tag, ptr, len) ((void)0)
	#define KROMA_SEP(...)               ((void)0)
	#define KROMA_WATCH(tag, var)		 ((void)0)
	#define KROMA_PINS(tag, ...)         ((void)0)
	#define KROMA_APINS(tag, ...)        ((void)0)
	#define KROMA_BENCH(tag, label)      ((void)0)
	#define KROMA_EVERY(intervalMs, stmt)     ((void)0)
	#define KROMA_ASSERT(tag, cond, fmt, ...) ((void)0)
	#define KROMA_BAR(tag, label, cur, maxVal)	((void)0)
	#define KROMA_SPARK(tag, label, series)		((void)0)
#endif

