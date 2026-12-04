#include <Kroma.h>

void setup() {
	Serial.begin(115200);
	while (!Serial) {
		delay(10);
	}

	KROMA_SEP("PACKET INSPECTOR");
	uint8_t frame[] = {
        0x7E, 0x01, 0x10, 0x00, 'K', 'R', 'O', 'M',
        'A',  0x00, 0xFF, 0xA4, 0x1B, 0xDE, 0xAD, 0xBE, 0xEF
    };

	KROMA_HEXDUMP("PROTO", frame, sizeof(frame));
}

void loop() {

}