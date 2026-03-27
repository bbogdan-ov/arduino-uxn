set positional-arguments

build rom: (_prebuild rom)
	arduino-cli compile -b arduino:avr:mega --libraries libs

upload rom: (_prebuild rom)
	sudo arduino-cli compile -b arduino:avr:mega -p /dev/ttyUSB0 --upload --libraries libs

monitor:
	sudo arduino-cli monitor -b arduino:avr:mega -p /dev/ttyUSB0

_prebuild rom: (asm rom)
	dd if=/dev/zero bs=256 count=1 of=rom.rom > /dev/null
	cat output.rom >> rom.rom
	truncate -s 4096 rom.rom
	xxd -i rom.rom > rom.h
	rm output.rom rom.rom

asm rom:
	uxnsmal {{rom}}
