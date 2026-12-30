// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_execute.h
//      Purpose :   The 6803's instructions
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It is included by ONE C file of the application, after macros that say how memory is read and written, so that
//      they are compiled into it :
//
//          #define CPU_READ(cpu,address)       ...     (address is uint16_t, gives uint8_t)
//          #define CPU_WRITE(cpu,address,data) ...
//          #define CPU_FETCH(cpu,address)      ...     Instructions. It can miss out the chips.
//          #include "cpu_execute.h"
//
//      The registers in cpu are out of date while CPUExecute() runs, as they are in locals. cpu->remaining isn't.
//
//      An instruction's cycles are counted before it is done, so when it reads or writes, the time is that of its last
//      cycle. The timer isn't counted : when it will next do something is known, and it runs until then.
//

#pragma once

#include "cpu_module.h"

static const uint8_t cpuCycles[256] = {                                             // From Motorola's data sheet. Undefined ones are 2.
    2,2,2,2,3,3,2,2,3,3,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, 3,3,4,4,3,3,3,3,5,5,3,10,4,10,9,12,
    2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, 2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,
    6,6,6,6,6,6,6,6,6,6,6,6,6,6,3,6, 6,6,6,6,6,6,6,6,6,6,6,6,6,6,3,6,
    2,2,2,4,2,2,2,2,2,2,2,2,4,6,3,3, 3,3,3,5,3,3,3,3,3,3,3,3,5,5,4,4,
    4,4,4,6,4,4,4,4,4,4,4,4,6,6,5,5, 4,4,4,6,4,4,4,4,4,4,4,4,6,6,5,5,
    2,2,2,4,2,2,2,2,2,2,2,2,3,2,3,3, 3,3,3,5,3,3,3,3,3,3,3,3,4,4,4,4,
    4,4,4,6,4,4,4,4,4,4,4,4,5,5,5,5, 4,4,4,6,4,4,4,4,4,4,4,4,5,5,5,5
};

#define INTERRUPT_CYCLES    (12)
#define FROM_WAIT_CYCLES    (4)                                                     // (The rest were WAI's.)

#define RD(ad)      ((uint32_t)(cpu->remaining = left,CPU_READ(cpu,(uint16_t)(ad))))
#define WR(ad,d)    { cpu->remaining = left;CPU_WRITE(cpu,(uint16_t)(ad),(uint8_t)(d)); }
#define FETCH(ad)   ((uint32_t)CPU_FETCH(cpu,(uint16_t)(ad)))
#define PUSH(d)     { WR(s,d);s--; }
#define PULL()      (s++,RD(s))
#define PUSH16(d)   { const uint32_t _w = (d);PUSH(_w);PUSH(_w >> 8); }

#define SIGN8(r)    ((((r) >> 7) & 1) * CPU_CC_N)
#define SIGN16(r)   ((((r) >> 15) & 1) * CPU_CC_N)
#define ZERO(r)     (((r) == 0) * CPU_CC_Z)
#define KEEP(bits)  (cc & ~(bits))
#define NZV         (CPU_CC_N | CPU_CC_Z | CPU_CC_V)
#define NZVC        (NZV | CPU_CC_C)

#define LOGIC8(r)   cc = KEEP(NZV) | SIGN8(r) | ZERO((uint8_t)(r))
#define LOGIC16(r)  cc = KEEP(NZV) | SIGN16(r) | ZERO((uint16_t)(r))
//
//      n + m + carry, into r : with H for 8 bits
//
#define ADD8(r,n,m,c) { const uint32_t _n = (n),_m = (m),_r = _n + _m + (c); \
        cc = KEEP(NZVC | CPU_CC_H) | SIGN8(_r) | ZERO((uint8_t)_r) | ((((_n ^ _r) & (_m ^ _r)) >> 6) & 2) | ((_r >> 8) & 1) | (((_n ^ _m ^ _r) & 16) << 1);r = (uint8_t)_r; }
#define SUB8(r,n,m,c) { const uint32_t _n = (n),_m = (m),_r = _n - _m - (c); \
        cc = KEEP(NZVC) | SIGN8(_r) | ZERO((uint8_t)_r) | ((((_n ^ _m) & (_n ^ _r)) >> 6) & 2) | ((_r >> 8) & 1);r = (uint8_t)_r; }
#define ADD16(r,n,m) { const uint32_t _n = (n),_m = (m),_r = _n + _m; \
        cc = KEEP(NZVC) | SIGN16(_r) | ZERO((uint16_t)_r) | ((((_n ^ _r) & (_m ^ _r)) >> 14) & 2) | ((_r >> 16) & 1);r = (uint16_t)_r; }
#define SUB16(r,n,m) { const uint32_t _n = (n),_m = (m),_r = _n - _m; \
        cc = KEEP(NZVC) | SIGN16(_r) | ZERO((uint16_t)_r) | ((((_n ^ _m) & (_n ^ _r)) >> 14) & 2) | ((_r >> 16) & 1);r = (uint16_t)_r; }
//
//      The shifts have V as N exclusive or C.
//
#define SHIFTED(r,c) { const uint32_t _c = (c),_s = ((r) >> 7) & 1;cc = KEEP(NZVC) | SIGN8(r) | ZERO((uint8_t)(r)) | ((_c ^ _s) << 1) | _c; }

#define GETD()      (((uint32_t)a << 8) | b)
#define SETD(n)     { const uint32_t _d = (n);a = (uint8_t)(_d >> 8);b = (uint8_t)_d; }

/**
 * @brief      The instructions that change a byte : all of $40-$7F, but JMP.
 */
#define CHANGE(op,get,put) \
        case op + 0x0: { const uint32_t n = get;uint32_t r;SUB8(r,0,n,0);put(r);break; }                                     /* NEG */ \
        case op + 0x3: { const uint32_t r = (uint8_t)~get;cc = (KEEP(NZVC)) | SIGN8(r) | ZERO(r) | 1;put(r);break; }         /* COM */ \
        case op + 0x4: { const uint32_t n = get,r = n >> 1;SHIFTED(r,n & 1);put(r);break; }                                  /* LSR */ \
        case op + 0x6: { const uint32_t n = get,r = (n >> 1) | ((cc & 1) << 7);SHIFTED(r,n & 1);put(r);break; }              /* ROR */ \
        case op + 0x7: { const uint32_t n = get,r = (n >> 1) | (n & 0x80);SHIFTED(r,n & 1);put(r);break; }                   /* ASR */ \
        case op + 0x8: { const uint32_t n = get,r = (uint8_t)(n << 1);SHIFTED(r,n >> 7);put(r);break; }                      /* ASL */ \
        case op + 0x9: { const uint32_t n = get,r = (uint8_t)((n << 1) | (cc & 1));SHIFTED(r,n >> 7);put(r);break; }         /* ROL */ \
        case op + 0xA: { const uint32_t r = (uint8_t)(get - 1);LOGIC8(r);cc |= (r == 0x7F) << 1;put(r);break; }              /* DEC */ \
        case op + 0xC: { const uint32_t r = (uint8_t)(get + 1);LOGIC8(r);cc |= (r == 0x80) << 1;put(r);break; }              /* INC */ \
        case op + 0xD: { const uint32_t r = get;LOGIC8(r);cc &= ~CPU_CC_C;break; }                                           /* TST */ \
        case op + 0xF: { cc = (KEEP(NZVC)) | CPU_CC_Z;put(0);break; }                                                        /* CLR */
#define PUTA(r)     a = (uint8_t)(r)
#define PUTB(r)     b = (uint8_t)(r)
#define PUTM(r)     WR(ea,r)

/**
 * @brief      The instructions with an accumulator, for one way to find the operand.
 */
#define ARITHMETIC(op,r,find) \
        case op + 0x0: { find;SUB8(r,r,RD(ea),0);break; } \
        case op + 0x1: { uint8_t none;find;SUB8(none,r,RD(ea),0);(void)none;break; } \
        case op + 0x2: { find;const uint32_t m = RD(ea);SUB8(r,r,m,cc & 1);break; } \
        case op + 0x4: { find;r &= RD(ea);LOGIC8(r);break; } \
        case op + 0x5: { find;const uint32_t m = r & RD(ea);LOGIC8(m);break; } \
        case op + 0x6: { find;r = RD(ea);LOGIC8(r);break; } \
        case op + 0x8: { find;r ^= RD(ea);LOGIC8(r);break; } \
        case op + 0x9: { find;const uint32_t m = RD(ea);ADD8(r,r,m,cc & 1);break; } \
        case op + 0xA: { find;r |= RD(ea);LOGIC8(r);break; } \
        case op + 0xB: { find;const uint32_t m = RD(ea);ADD8(r,r,m,0);break; }
#define WIDE(op,find) \
        case op + 0x03: { find;const uint32_t m = READ16();uint32_t r;SUB16(r,GETD(),m);SETD(r);break; }                     /* SUBD */ \
        case op + 0x0C: { find;const uint32_t m = READ16();uint32_t r;SUB16(r,x,m);(void)r;break; }                          /* CPX */ \
        case op + 0x0E: { find;s = READ16();LOGIC16(s);break; }                                                              /* LDS */ \
        case op + 0x43: { find;const uint32_t m = READ16();uint32_t r;ADD16(r,GETD(),m);SETD(r);break; }                     /* ADDD */ \
        case op + 0x4C: { find;const uint32_t m = READ16();SETD(m);LOGIC16(m);break; }                                       /* LDD */ \
        case op + 0x4E: { find;x = READ16();LOGIC16(x);break; }                                                              /* LDX */
#define STORES(op,find) \
        case op + 0x07: { find;LOGIC8(a);WR(ea,a);break; } \
        case op + 0x0D: { find;PUSH16(pc);pc = ea;break; }                                                                   /* JSR */ \
        case op + 0x0F: { find;LOGIC16(s);WRITE16(s);break; } \
        case op + 0x47: { find;LOGIC8(b);WR(ea,b);break; } \
        case op + 0x4D: { find;LOGIC16(GETD());WRITE16(GETD());break; } \
        case op + 0x4F: { find;LOGIC16(x);WRITE16(x);break; }

#define IMMEDIATE   ea = pc++
#define IMMEDIATE2  ea = pc;pc += 2
#define DIRECT      ea = FETCH(pc);pc++
#define INDEXED     ea = (uint16_t)(x + FETCH(pc));pc++
#define EXTENDED    ea = (FETCH(pc) << 8) | FETCH(pc + 1);pc += 2

#define READ16()    _CPURead16(cpu,(uint16_t)ea,left)
#define WRITE16(d)  { const uint32_t _w = (d);cpu->remaining = left + 1;CPU_WRITE(cpu,(uint16_t)ea,(uint8_t)(_w >> 8));WR(ea + 1,_w); }

static inline __attribute__((always_inline)) uint32_t _CPURead16(CPU6803STATE *cpu,uint16_t address,int left) {
    cpu->remaining = left + 1;                                                      // (A cycle before the last)
    const uint32_t high = CPU_READ(cpu,address);
    cpu->remaining = left;
    return (high << 8) | CPU_READ(cpu,(uint16_t)(address + 1));
}

void CPUReset(CPU6803STATE *cpu) {
    cpu->cc = 0xC0 | CPU_CC_I;
    cpu->isWaiting = cpu->oneMore = cpu->nmi = cpu->breakHit = false;
    cpu->totalCycles = cpu->idleCycles = cpu->endAt = 0;
    cpu->remaining = 0;cpu->undefinedCount = 0;
    CPUResetChip(cpu);
    cpu->pc = _CPURead16(cpu,0xFFFE,0);
}

/**
 * @return     The vector of the interrupt that is wanted most, or 0.
 */
static uint16_t KEEPINRAM(_CPUWanted)(CPU6803STATE *cpu,uint8_t cc) {
    if (cpu->nmi) { cpu->nmi = false;return 0xFFFC; }
    if (cc & CPU_CC_I) return 0;
    if (cpu->irq) return 0xFFF8;
    const uint8_t on = cpu->tcsr & (cpu->tcsr << 3);                                // Each flag, and its enable three bits below
    return (on & CPU_TIMER_CAPTURE) ? 0xFFF6 : (on & CPU_TIMER_COMPARE) ? 0xFFF4 : (on & CPU_TIMER_OVERFLOW) ? 0xFFF2 : 0;
}

int KEEPINRAM(CPUExecute)(CPU6803STATE *cpu,int cycles) {
    uint32_t a = cpu->a,b = cpu->b,cc = cpu->cc,ea;
    uint16_t x = cpu->x,s = cpu->s,pc = cpu->pc;
    int left = cycles;
    const uint64_t start = cpu->totalCycles;
    cpu->endAt = start + cycles;cpu->breakHit = false;
    while (left > 0 && !cpu->breakHit) {
        const int64_t now = (int64_t)cpu->endAt - left;
        CPUTimer(cpu,now);
        cpu->lookAgain = false;
        int64_t next = (cpu->compareAt < cpu->overflowAt) ? cpu->compareAt : cpu->overflowAt;
        int stop = (next - now < left) ? left - (int)(next - now) : 0;              // Run until this much is left.
        if (cpu->oneMore) {
            cpu->oneMore = false;stop = left - 1;
        } else {
            const uint16_t vector = _CPUWanted(cpu,cc);
            if (vector != 0) {
                left -= cpu->isWaiting ? FROM_WAIT_CYCLES : INTERRUPT_CYCLES;
                if (!cpu->isWaiting) { PUSH16(pc);PUSH16(x);PUSH(a);PUSH(b);PUSH(cc | 0xC0); }
                cpu->isWaiting = false;
                cc |= CPU_CC_I;
                pc = _CPURead16(cpu,vector,left);
                continue;
            }
        }
        if (cpu->isWaiting) { cpu->idleCycles += left - stop;left = stop;continue; }
        do {
            const uint32_t op = FETCH(pc);
            pc++;
            left -= cpuCycles[op];
            switch (op) {
                case 0x01: break;                                                   // NOP
                case 0x04: { const uint32_t d = GETD(),r = d >> 1;cc = KEEP(NZVC) | ZERO(r) | ((d & 1) * 3);SETD(r);break; } // LSRD
                case 0x05: {                                                        // ASLD
                    const uint32_t d = GETD(),r = (uint16_t)(d << 1),c = d >> 15;
                    cc = KEEP(NZVC) | SIGN16(r) | ZERO(r) | ((c ^ (r >> 15)) << 1) | c;SETD(r);break;
                }
                case 0x06: cc = a | 0xC0;cpu->oneMore = cpu->lookAgain = true;break; // TAP
                case 0x07: a = cc | 0xC0;break;                                     // TPA
                case 0x08: x++;cc = KEEP(CPU_CC_Z) | ZERO(x);break;
                case 0x09: x--;cc = KEEP(CPU_CC_Z) | ZERO(x);break;
                case 0x0A: cc &= ~CPU_CC_V;break;
                case 0x0B: cc |= CPU_CC_V;break;
                case 0x0C: cc &= ~CPU_CC_C;break;
                case 0x0D: cc |= CPU_CC_C;break;
                case 0x0E: if (cc & CPU_CC_I) cpu->oneMore = cpu->lookAgain = true;cc &= ~CPU_CC_I;break; // CLI
                case 0x0F: cc |= CPU_CC_I;break;

                case 0x10: SUB8(a,a,b,0);break;                                     // SBA, CBA
                case 0x11: { uint8_t none;SUB8(none,a,b,0);(void)none;break; }
                case 0x16: b = a;LOGIC8(b);break;                                   // TAB, TBA
                case 0x17: a = b;LOGIC8(a);break;
                case 0x19: {                                                        // DAA
                    uint32_t add = 0;
                    if ((a & 15) > 9 || (cc & CPU_CC_H)) add |= 0x06;
                    if (a > 0x99 || (cc & CPU_CC_C)) add |= 0x60;
                    const uint32_t r = a + add;
                    cc = KEEP(NZV) | SIGN8(r) | ZERO((uint8_t)r) | (r >> 8);a = (uint8_t)r;break;    // (C stays, if it was set. V isn't defined, and MAME has 0.)
                }
                case 0x1B: ADD8(a,a,b,0);break;                                     // ABA

                #define BRANCH(op,test) case op: { const int8_t to = (int8_t)FETCH(pc);pc++;if (test) pc += to;break; }
                #define N       ((cc >> 3) & 1)
                #define V       ((cc >> 1) & 1)
                BRANCH(0x20,true)                   BRANCH(0x21,false)
                BRANCH(0x22,!(cc & 5))              BRANCH(0x23,cc & 5)
                BRANCH(0x24,!(cc & 1))              BRANCH(0x25,cc & 1)
                BRANCH(0x26,!(cc & 4))              BRANCH(0x27,cc & 4)
                BRANCH(0x28,!V)                     BRANCH(0x29,V)
                BRANCH(0x2A,!N)                     BRANCH(0x2B,N)
                BRANCH(0x2C,N == V)                 BRANCH(0x2D,N != V)
                BRANCH(0x2E,N == V && !(cc & 4))    BRANCH(0x2F,N != V || (cc & 4))

                case 0x30: x = s + 1;break;                                         // TSX
                case 0x31: s++;break;
                case 0x32: a = PULL();break;
                case 0x33: b = PULL();break;
                case 0x34: s--;break;
                case 0x35: s = x - 1;break;                                         // TXS
                case 0x36: PUSH(a);break;
                case 0x37: PUSH(b);break;
                case 0x38: { const uint32_t high = PULL();x = (high << 8) | PULL();break; } // PULX
                case 0x39: { const uint32_t high = PULL();pc = (high << 8) | PULL();break; } // RTS
                case 0x3A: x += b;break;                                            // ABX
                case 0x3B: {                                                        // RTI
                    cc = PULL() | 0xC0;b = PULL();a = PULL();
                    uint32_t high = PULL();x = (high << 8) | PULL();
                    high = PULL();pc = (high << 8) | PULL();
                    cpu->lookAgain = true;break;
                }
                case 0x3C: PUSH16(x);break;
                case 0x3D: { const uint32_t r = a * b;SETD(r);cc = KEEP(CPU_CC_C) | ((r >> 7) & 1);break; } // MUL
                case 0x3E: PUSH16(pc);PUSH16(x);PUSH(a);PUSH(b);PUSH(cc | 0xC0);cpu->isWaiting = cpu->lookAgain = true;break; // WAI
                case 0x3F: PUSH16(pc);PUSH16(x);PUSH(a);PUSH(b);PUSH(cc | 0xC0);cc |= CPU_CC_I;pc = _CPURead16(cpu,0xFFFA,left);break; // SWI

                CHANGE(0x40,a,PUTA)
                CHANGE(0x50,b,PUTB)
                case 0x6E: INDEXED;pc = ea;break;                                   // JMP
                case 0x7E: EXTENDED;pc = ea;break;
                #define BYTE()  RD(ea)
                default:
                    if (op >= 0x60 && op < 0x80 && ((0xB7D9 >> (op & 15)) & 1)) {   // The same as $40, of a byte in memory
                        if (op < 0x70) { INDEXED; } else { EXTENDED; }
                        switch (op & 15) { CHANGE(0x0,BYTE(),PUTM) default: break; }
                        break;
                    }
                    if (op == CPU_BREAK_OPCODE && cpu->breakEnabled) { pc--;left += cpuCycles[op];cpu->breakHit = true;break; }
                    cpu->undefinedCount++;cpu->undefinedPC = pc - 1;
                    break;

                ARITHMETIC(0x80,a,IMMEDIATE)        ARITHMETIC(0xC0,b,IMMEDIATE)        WIDE(0x80,IMMEDIATE2)
                ARITHMETIC(0x90,a,DIRECT)           ARITHMETIC(0xD0,b,DIRECT)           WIDE(0x90,DIRECT)       STORES(0x90,DIRECT)
                ARITHMETIC(0xA0,a,INDEXED)          ARITHMETIC(0xE0,b,INDEXED)          WIDE(0xA0,INDEXED)      STORES(0xA0,INDEXED)
                ARITHMETIC(0xB0,a,EXTENDED)         ARITHMETIC(0xF0,b,EXTENDED)         WIDE(0xB0,EXTENDED)     STORES(0xB0,EXTENDED)
                case 0x8D: { const int8_t to = (int8_t)FETCH(pc);pc++;PUSH16(pc);pc += to;break; } // BSR
            }
        } while (left > stop && !cpu->lookAgain && !cpu->breakHit);
    }
    cpu->a = a;cpu->b = b;cpu->cc = cc;cpu->x = x;cpu->s = s;cpu->pc = pc;
    cpu->remaining = 0;
    cpu->totalCycles = start + (cycles - left);
    cpu->endAt = cpu->totalCycles;
    return cycles - left;
}

#undef N
#undef V
#undef RD
#undef WR
#undef PUSH
#undef PULL
