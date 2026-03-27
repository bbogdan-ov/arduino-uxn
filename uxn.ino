#include "rom.h"
#include "emu.h"

static_assert(sizeof(rom_rom) == RAM_SIZE);

i16 loop_vector;
u8 pin, key;

u16 dei(u8 port) {
	switch (port) {
		// Loop
		/* millis */ case 0x08: return (u16)millis(); // let it overflow

		// Digital
		/* read */ case 0x13: if (pin) return digitalRead(pin); break;
	}

	return 0;
}
void deo(u8 port, u8 value) {
	dev[port] = value;

	switch (port) {
		// Loop
		/* vector  */ case 0x00+1: loop_vector = GET2(dev, 0x00); break;
		/* print   */ case 0x02+1: Serial.print((char*)(ram) + GET2(dev, 0x02)); break;
		/* println */ case 0x04+1: Serial.println((char*)(ram) + GET2(dev, 0x04)); break;
		/* delay   */ case 0x06+1: delay(GET2(dev, 0x06)); break;

		// Digital
		/* led   */ case 0x10: digitalWrite(LED_BUILTIN, dev[0x10]); break;
		/* pin   */ case 0x11: pin = dev[0x11]; break;
		/* mode  */ case 0x12: if (pin) pinMode(pin, dev[0x12]); break;
		/* write */ case 0x14: if (pin) digitalWrite(pin, dev[0x14]); break;
	}
}
void hook(u8 opcode) {}

void setup() {
	Serial.begin(9600);

	pinMode(LED_BUILTIN, OUTPUT);

	ram = rom_rom;
	eval(0x100);
}

void loop() {
	if (loop_vector > 0)
		eval(loop_vector);
}
