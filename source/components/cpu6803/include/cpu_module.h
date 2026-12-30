// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_module.h
//      Purpose :   The 6803 : the processor, with its timer, ports and RAM's switch
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "common_module.h"

typedef struct _CPU6803State {
    uint8_t a,b,cc;                                                                 // D is A:B. The top two bits of CC are always 1.
    uint16_t x,s,pc;
    bool isWaiting;                                                                 // After WAI : its registers are stacked already.
    bool oneMore;                                                                   // After CLI or TAP, one more instruction is run before an interrupt.
    bool lookAgain;                                                                 // An interrupt may be wanted, or the timer has changed.
    bool irq,nmi;                                                                   // IRQ1 is a level ; NMI is an edge that has been seen
    uint64_t totalCycles;                                                           // Cycles run since the reset,
    uint64_t idleCycles;                                                            // of which it was waiting for these
    int remaining;                                                                  // Of the cycles CPUExecute() was asked for, while it reads or writes a chip.
    uint64_t endAt;                                                                 // And when those end : the time is endAt - remaining.
    uint32_t undefinedCount;                                                        // Undefined opcodes met (they do nothing),
    uint16_t undefinedPC;                                                           // and where the last was
    bool breakEnabled;                                                              // Debugger : CPU_BREAK_OPCODE stops it,
    bool breakHit;                                                                  // and sets this, the PC on the opcode.
//
//      What is on the chip
//
    uint8_t direction[2],output[2];                                                 // Ports 1 and 2 : a 1 is an output
    uint8_t (*input)(int port);                                                     // The pins of port 1 or 2, from outside
    void (*changed)(int port,uint8_t pins);                                         // The program has changed them. (An input is 1.)
    uint8_t tcsr,seen;                                                              // The timer's flags, and which had been read
    uint16_t compare,capture;
    uint8_t low;                                                                    // The counter's low byte, kept when its high byte is read
    int64_t zeroAt,compareAt,overflowAt;                                            // When the counter was 0, and when things will next happen
    uint8_t rate,serial;                                                            // The serial port's registers. Nothing is joined to it.
    uint8_t ramControl;
} CPU6803STATE;

#define CPU_BREAK_OPCODE    (0x02)                                                  // (Undefined on a 6803.)

#define CPU_CC_H            (0x20)                                                  // Condition code bits
#define CPU_CC_I            (0x10)
#define CPU_CC_N            (0x08)
#define CPU_CC_Z            (0x04)
#define CPU_CC_V            (0x02)
#define CPU_CC_C            (0x01)

#define CPU_TIMER_CAPTURE   (0x80)                                                  // TCSR's bits : what has happened. The next three allow the interrupts.
#define CPU_TIMER_COMPARE   (0x40)
#define CPU_TIMER_OVERFLOW  (0x20)
#define CPU_TIMER_RISING    (0x02)

//      cpu_chip.c
void CPUResetChip(CPU6803STATE *cpu);                                               // (CPUReset() does it.)
uint8_t CPUReadRegister(CPU6803STATE *cpu,uint16_t address);                        // $0000-$001F
void CPUWriteRegister(CPU6803STATE *cpu,uint16_t address,uint8_t data);
bool CPUHasRAM(const CPU6803STATE *cpu);                                            // Its own, at $0080-$00FF, is on.
void CPUCapture(CPU6803STATE *cpu,bool level);                                      // P20 has changed, now.
void CPUTimer(CPU6803STATE *cpu,int64_t now);                                       // Bring its flags up to date
uint16_t CPUCounter(const CPU6803STATE *cpu,int64_t now);
//
//      Defined by cpu_execute.h, in the file that includes it
//
void CPUReset(CPU6803STATE *cpu);                                                   // The PC is loaded from $FFFE.
int CPUExecute(CPU6803STATE *cpu,int cycles);                                       // Run for at least that many, returns how many it was.
