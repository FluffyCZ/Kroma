#include <Kroma.h>

void setup() {
	Serial.begin(115200);
	while (!Serial) {
		delay(10);
	}

	KROMA_SEP("KROMA BASIC LOGGING");
	KROMA_TRACE("BOOT", "Checking peripherals...");
	KROMA_DEBUG("ADC", "Raw A0 reading: %d (%.2f V)", 432, 1.41f);
	KROMA_INFO("WIFI", "Connecting to AP '%s'...", "IoT_Network");
	KROMA_SUCCESS("WIFI", "Connected! IP: %s", "192.168.1.42");
	KROMA_WARN("TEMP", "Sensor temperature high: %.1f C", 76.5f);
	KROMA_ERROR("HTTP", "Telemetry POST failed (status %d)", 503);
}

void loop() {
	static unsigned long lastTick = 0;
	if (millis() - lastTick >= 2000) {
		lastTick = millis();
		KROMA_INFO("HEARTBEAT", "Uptime: %lu ms", millis());
	}
}