// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_chip.c
//      Purpose :   What is on the 6803's chip : its timer, two ports, and the RAM's switch
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      The timer counts cycles for ever, 16 bits. When it is the same as the compare register, OCF is set, and when it
//      goes round to 0, TOF. A flag is cleared by reading TCSR while it is set, and then using its register.
//
//      The counter isn't counted : it is the time, less when it was 0. The times that the two flags will next be set
//      are known too, and CPUExecute() stops at those.
//
//      There is a serial port, but nothing is ever sent or received : a transmitted byte has always gone.
//

#include "cpu_module.h"

enum { P1DDR,P2DDR,P1DATA,P2DATA,TCSR = 8,COUNTER_HIGH,COUNTER_LOW,COMPARE_HIGH,COMPARE_LOW,CAPTURE_HIGH,CAPTURE_LOW,
       SERIAL_RATE = 0x10,SERIAL_CONTROL,SERIAL_RECEIVE,SERIAL_SEND,RAM_CONTROL };

#define TCSR_WRITTEN    (0x1F)
#define SERIAL_EMPTY    (0x20)                                                      // The byte to be sent has gone.
#define RAM_ON          (0x40)
#define PORT2_PINS      (0x1F)                                                      // The rest are the mode that it was started in.
#define MODE_2          (0x40)                                                      // The MC-10's : its RAM, but no ROM, on the chip
#define COUNTER_PRESET  (0xFFF8)                                                    // What writing the counter makes it, whatever is written

static int64_t KEEPINRAM(_Now)(const CPU6803STATE *cpu) { return (int64_t)cpu->endAt - cpu->remaining; }

uint16_t KEEPINRAM(CPUCounter)(const CPU6803STATE *cpu,int64_t now) { return (uint16_t)(now - cpu->zeroAt); }
bool KEEPINRAM(CPUHasRAM)(const CPU6803STATE *cpu) { return (cpu->ramControl & RAM_ON) != 0; }

static void KEEPINRAM(_Plan)(CPU6803STATE *cpu,int64_t now) {
    const uint16_t counter = CPUCounter(cpu,now),wait = cpu->compare - counter;
    cpu->compareAt = now + ((wait == 0) ? 0x10000 : wait);
    cpu->overflowAt = now + 0x10000 - counter;
    cpu->lookAgain = true;
}

void KEEPINRAM(CPUTimer)(CPU6803STATE *cpu,int64_t now) {
    while (now >= cpu->compareAt) { cpu->tcsr |= CPU_TIMER_COMPARE;cpu->compareAt += 0x10000; }
    while (now >= cpu->overflowAt) { cpu->tcsr |= CPU_TIMER_OVERFLOW;cpu->overflowAt += 0x10000; }
}

void CPUResetChip(CPU6803STATE *cpu) {
    cpu->direction[0] = cpu->direction[1] = 0;
    cpu->tcsr = cpu->seen = 0;
    cpu->compare = 0xFFFF;cpu->capture = 0;
    cpu->zeroAt = 0;
    cpu->rate = 0;cpu->serial = 0;
    cpu->ramControl = RAM_ON;
    _Plan(cpu,0);
}

void CPUCapture(CPU6803STATE *cpu,bool level) {
    if (level != ((cpu->tcsr & CPU_TIMER_RISING) != 0)) return;
    cpu->capture = CPUCounter(cpu,_Now(cpu));
    cpu->tcsr |= CPU_TIMER_CAPTURE;cpu->lookAgain = true;
}

/**
 * @brief      A flag that TCSR was read with is cleared, now that its register is used.
 */
static void KEEPINRAM(_Clear)(CPU6803STATE *cpu,uint8_t flag) { cpu->tcsr &= ~(cpu->seen & flag);cpu->seen &= ~flag; }

static void KEEPINRAM(_Changed)(CPU6803STATE *cpu,int port) {
    if (cpu->changed != NULL) (*cpu->changed)(port + 1,cpu->output[port] | (uint8_t)~cpu->direction[port]);
}

uint8_t KEEPINRAM(CPUReadRegister)(CPU6803STATE *cpu,uint16_t address) {
    const int64_t now = _Now(cpu);
    switch (address) {
        case P1DATA: case P2DATA: {
            const int port = address - P1DATA;
            const uint8_t pins = (cpu->input != NULL) ? (*cpu->input)(port + 1) : 0xFF;
            const uint8_t all = (cpu->output[port] & cpu->direction[port]) | (pins & ~cpu->direction[port]);
            return (port == 0) ? all : (all & PORT2_PINS) | MODE_2;
        }
        case TCSR: CPUTimer(cpu,now);cpu->seen = cpu->tcsr & ~TCSR_WRITTEN;return cpu->tcsr;
        case COUNTER_HIGH: CPUTimer(cpu,now);_Clear(cpu,CPU_TIMER_OVERFLOW);cpu->low = CPUCounter(cpu,now);return CPUCounter(cpu,now) >> 8;
        case COUNTER_LOW: return cpu->low;
        case COMPARE_HIGH: return cpu->compare >> 8;
        case COMPARE_LOW: return cpu->compare;
        case CAPTURE_HIGH: _Clear(cpu,CPU_TIMER_CAPTURE);return cpu->capture >> 8;
        case CAPTURE_LOW: return cpu->capture;
        case SERIAL_CONTROL: return cpu->serial | SERIAL_EMPTY;
        case SERIAL_RECEIVE: return 0;
        case RAM_CONTROL: return cpu->ramControl | 0x3F;
    }
    return 0xFF;                                                                    // Those that can only be written, and ports 3 and 4, which are the bus
}

void KEEPINRAM(CPUWriteRegister)(CPU6803STATE *cpu,uint16_t address,uint8_t data) {
    const int64_t now = _Now(cpu);
    CPUTimer(cpu,now);
    switch (address) {
        case P1DDR: case P2DDR: cpu->direction[address] = data;_Changed(cpu,address);break;
        case P1DATA: case P2DATA: cpu->output[address - P1DATA] = data;_Changed(cpu,address - P1DATA);break;
        case TCSR: cpu->tcsr = (cpu->tcsr & ~TCSR_WRITTEN) | (data & TCSR_WRITTEN);cpu->lookAgain = true;break;
        case COUNTER_HIGH: cpu->zeroAt = now - COUNTER_PRESET;_Plan(cpu,now);break;
        case COMPARE_HIGH: cpu->compare = (cpu->compare & 0xFF) | (data << 8);_Clear(cpu,CPU_TIMER_COMPARE);_Plan(cpu,now);break;
        case COMPARE_LOW: cpu->compare = (cpu->compare & 0xFF00) | data;_Clear(cpu,CPU_TIMER_COMPARE);_Plan(cpu,now);break;
        case SERIAL_RATE: cpu->rate = data;break;
        case SERIAL_CONTROL: cpu->serial = data & 0x1F;break;
        case RAM_CONTROL: cpu->ramControl = data & 0xC0;break;
    }
}
