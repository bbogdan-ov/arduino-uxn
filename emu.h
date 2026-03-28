#define RAM_SIZE 0x1000
#define START    0x100

#define WS 0
#define RS 1

#ifndef ARDUINO
typedef uint8_t u8;
typedef int8_t i8;
typedef uint16_t u16;
typedef int16_t i16;
#else
#define u8 uint8_t
#define i8 int8_t
#define u16 uint16_t
#define i16 int16_t
#endif

u8 *ram = NULL;
u8 dev[0x100]; // Device ports.
u8 stack[2][0x100]; // Stacks.
u8 sp[2]; // Stack pointers.
u16 pc; // Program counter.

#define GET2(arr, idx) ((arr)[idx] << 8 | (arr)[idx + 1])

// Consume a byte at the program counter.
#define NEXT() (pc+1 < RAM_SIZE ? ram[pc++] : 0)
#define PEEK1(addr) ((addr) < RAM_SIZE ? ram[addr] : 0)
#define PEEK2(addr) ((addr)+1 < RAM_SIZE ? (u16)(ram[addr] << 8 | ram[addr+1]) : 0)
#define POKE1(addr, b) if ((addr) < RAM_SIZE) { ram[addr] = b; }
#define POKE2(addr, b) if ((addr)+1 < RAM_SIZE) { ram[addr] = b >> 8; ram[addr+1] = b & 0xff; }
// Get an immediate short from the RAM.
#define IMM() imm = NEXT() << 8; imm |= NEXT();

#define TOP1(n) stack[_r][sp[_r] - (u8)(n)]
#define TOP2(n) ((u16)TOP1(n*2) << 8 | (u16)TOP1(n*2-1))
#define TOP(n) (_2 ? TOP2(n) : TOP1(n))
#define DEC1() stack[_r][--sp[_r]]
#define INC1() stack[_r][sp[_r]++]

#define JMP(addr) if (_2) {pc = addr;} else {pc += (i8)addr;}

#define POP1()    (u8) (_k ? TOP(1) : DEC1())
#define POP2()    (u16)(_k ? TOP2(1) : (DEC1() | DEC1() << 8))
#define POP()     (_2 ? POP2() : POP1())
#define POP_a()   (a=POP())
#define POP_ab()  (_k ? (b=TOP(1), a=TOP(2)) : (b=POP(), a=POP()))
#define POP_abc() (_k ? (c=TOP(1), b=TOP(2), a=TOP(3)) : (c=POP(), b=POP(), a=POP()))
#define POP_1b()  (_k ? (b=TOP(1), a=TOP1(2)) : (b=POP(), a=POP1()))
#define POP_a1()  (_k ? (b=TOP1(1), a=TOP(2)) : (b=POP1(), a=POP()))
#define POP_a2()  (_k ? (b=TOP2(1), a=TOP(2)) : (b=POP2(), a=POP()))

#define PUSH1(b) (INC1() = (u8)(b))
#define PUSH2(s) (INC1() = (s) >> 8, INC1() = (s) & 0xff)
#define PUSH(v)  (_2 ? (PUSH2(v)) : PUSH1(v))

#define RET() _r = 1

#define OP(code, ...) \
	/* OP    */ case 0x00|code: { _2=0; _r=0; _k=0; __VA_ARGS__; } break;\
	/* OP2   */ case 0x20|code: { _2=1; _r=0; _k=0; __VA_ARGS__; } break;\
	/* OPr   */ case 0x40|code: { _2=0; _r=1; _k=0; __VA_ARGS__; } break;\
	/* OP2r  */ case 0x60|code: { _2=1; _r=1; _k=0; __VA_ARGS__; } break;\
	/* OPk   */ case 0x80|code: { _2=0; _r=0; _k=1; __VA_ARGS__; } break;\
	/* OP2k  */ case 0xa0|code: { _2=1; _r=0; _k=1; __VA_ARGS__; } break;\
	/* OPrk  */ case 0xc0|code: { _2=0; _r=1; _k=1; __VA_ARGS__; } break;\
	/* OP2rk */ case 0xe0|code: { _2=1; _r=1; _k=1; __VA_ARGS__; } break;

u16  dei(u8 port);
void deo(u8 port, u8 value);
void hook(u8 opcode);

void eval(u16 addr) {
	pc = addr;

	while (true) {
		u16 imm = 0; // Immediate short.
		bool _2=0, _r=0, _k=0;
		u16 a=0, b=0, c=0;

		u8 opcode = NEXT();
		switch (opcode) {
		/* BRK */ case 0x00: hook(0x00); return;

		/* JCI */ case 0x20: if (POP()) { IMM(); pc += imm; } else pc += 2; break;
		/* JMI */ case 0x40: IMM(); pc += imm; break;
		/* JSI */ case 0x60: RET(); IMM(); PUSH(pc >> 8); PUSH(pc); pc += imm; break;

		/* LIT2 */ case 0xa0: PUSH(NEXT()); // fallthough
		/* LIT  */ case 0x80: PUSH(NEXT()); break;

		/* LIT2r */ case 0xe0: RET(); PUSH(NEXT()); // fallthough
		/* LITr  */ case 0xc0: RET(); PUSH(NEXT()); break;

		/* INC1 */ OP(0x01, PUSH(POP() + 1))
		/* POP */ OP(0x02, POP())
		/* NIP */ OP(0x03, POP_ab(); PUSH(b))
		/* SWP */ OP(0x04, POP_ab(); PUSH(b); PUSH(a))
		/* ROT */ OP(0x05, POP_abc(); PUSH(b); PUSH(c); PUSH(a))
		/* DUP */ OP(0x06, POP_a(); PUSH(a); PUSH(a))
		/* OVR */ OP(0x07, POP_ab(); PUSH(a); PUSH(b); PUSH(a);)

		/* EQU */ OP(0x08, POP_ab(); PUSH1(a == b))
		/* NEQ */ OP(0x09, POP_ab(); PUSH1(a != b))
		/* GTH */ OP(0x0a, POP_ab(); PUSH1(a > b))
		/* LTH */ OP(0x0b, POP_ab(); PUSH1(a < b))

		/* JMP */ OP(0x0c, JMP(POP()))
		/* JCN */ OP(0x0d, POP_1b(); if (a) JMP(b))
		/* JSR */ OP(0x0e, _r^=1; PUSH2(pc); _r^=1; JMP(POP()))
		/* STH */ OP(0x0f, a=POP(); _r^=1; PUSH(a))

		/* LDZ */ OP(0x10, a=POP1(); _2 ? PUSH2(PEEK2(a)) : PUSH1(PEEK1(a)) )
		/* STZ */ OP(0x11, POP_a1(); if(_2) {POKE2(b,a)} else {POKE1(b,a)} )
		/* LDR */ OP(0x12, a=POP1(); _2 ? PUSH2(PEEK2(pc+(i8)a)) : PUSH1(PEEK1(pc+(i8)a)) )
		/* STR */ OP(0x13, POP_a1(); if(_2) {POKE2(pc+(i8)a, b)} else {POKE1(pc+(i8)a, b)} )
		/* LDA */ OP(0x14, a=POP2(); _2 ? PUSH2(PEEK2(a)) : PUSH1(PEEK1(a)))
		/* STA */ OP(0x15, POP_a2(); if(_2) {POKE2(b,a)} else {POKE1(b,a)} )

		/* DEI */ OP(0x16, a=POP1(); _2 ? PUSH2(dei(a)) : PUSH1(dei(a)))
		/* DEO */ OP(0x17, POP_a1(); _2 ? (deo(b, a>>8), deo(b+1, a&0xff)) : deo(b, a))

		/* ADD */ OP(0x18, POP_ab(); PUSH(a + b))
		/* SUB */ OP(0x19, POP_ab(); PUSH(a - b))
		/* MUL */ OP(0x1a, POP_ab(); PUSH(a * b))
		/* DIV */ OP(0x1b, POP_ab(); PUSH(a / b))
		/* AND */ OP(0x1c, POP_ab(); PUSH(a & b))
		/* ORA */ OP(0x1d, POP_ab(); PUSH(a | b))
		/* EOR */ OP(0x1e, POP_ab(); PUSH(a ^ b))
		/* SFT */ OP(0x1f, POP_a1(); PUSH(a >> (b&0xf) << (b>>4)))
		}
		hook(opcode);
	}
}
