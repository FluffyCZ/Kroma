#include <Kroma.h>

void readSensors() {
	// Automatically measures time from the start of the function till the end
	KROMA_BENCH("SENSOR", "ReadAnalogBatch");

	int rawA0 = analogRead(A0);
	float voltage = (rawA0 / 1023.0f) * 5.0f;

	KROMA_WATCH("ADC", rawA0);
	KROMA_WATCH("ADC", voltage);
	KROMA_PINS("GPIO", 2, 3, 4, 5);
}

void setup() {
	Serial.begin(115200);
	while (!Serial) {
		delay(10);
	}

	KROMA_SEP("Kroma v1.0 - ARDUINO DEMO");

	bool sensorReady = true;
	KROMA_ASSERT("BOOT", sensorReady, "Sensor is not responding on the I2C!");

	KROMA_SUCCESS("BOOT", "System ready (buffer: %d B)", KROMA_BUFFER_SIZE);
}

void loop() {
	// Executes safely once every 2000 ms without flooding Serial
	KROMA_EVERY(2000, {
		readSensors();
	});
}