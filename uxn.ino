#include <Wire.h>

#include "rom.h"
#include "emu.h"

static_assert(sizeof(rom_rom) == RAM_SIZE);

i16 loop_vector;
u8 pin, analog_pin, key;

void print_stack(u8 *s, u8 len) {
	Serial.print("( ");
	for (u8 i = 0; i < len; i ++) {
		Serial.print(s[i], HEX);
		Serial.print(" ");
	}
	Serial.println(")");
}
void print_stacks(void) {
	print_stack(stack[WS], sp[WS]);
	print_stack(stack[RS], sp[RS]);
	Serial.print("\n");
}

u16 dei(u8 port) {
	switch (port) {
		// Loop
		/* millis */ case 0x0a: return (u16)millis(); // let it overflow

		// Digital
		/* read */ case 0x13: if (pin) return digitalRead(pin); break;

		// Analog
		/* read */ case 0x21: if (analog_pin) return analogRead(analog_pin); break;
	}

	return 0;
}
void deo(u8 port, u8 value) {
	dev[port] = value;

	switch (port) {
		// Loop
		/* vector     */ case 0x00+1: loop_vector = GET2(dev, 0x00); break;
		/* print      */ case 0x02+1: Serial.print((char*)(ram) + GET2(dev, 0x02)); break;
		/* println    */ case 0x04+1: Serial.println((char*)(ram) + GET2(dev, 0x04)); break;
		/* delay      */ case 0x06+1: delay(GET2(dev, 0x06)); break;
		/* delaymicro */ case 0x08+1: delayMicroseconds(GET2(dev, 0x08)); break;
		/* debug      */ case 0x0b: print_stacks(); break;

		// Digital
		/* led   */ case 0x10: digitalWrite(LED_BUILTIN, dev[0x10]); break;
		/* pin   */ case 0x11: pin = dev[0x11]; break;
		/* mode  */ case 0x12: if (pin) pinMode(pin, dev[0x12]); break;
		/* write */ case 0x14: if (pin) digitalWrite(pin, dev[0x14]); break;

		// Analog
		/* pin   */ case 0x20: analog_pin = dev[0x20]; break;
		/* write */ case 0x22: if (analog_pin) analogWrite(analog_pin, dev[0x22]); break;

		// Wire
		/* init  */ case 0x30: Wire.begin(); break;
		/* write */ case 0x31: Wire.write(dev[0x31]); break;
		/* begin */ case 0x32: Wire.beginTransmission(dev[0x32]); break;
		/* end   */ case 0x33: Wire.endTransmission(); break;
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
