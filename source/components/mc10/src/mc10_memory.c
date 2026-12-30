// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc10_memory.c
//      Purpose :   The memory, and the 6803 in it
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      $0000 the 6803's registers, and its own 128 bytes of RAM at $0080. $4000 RAM : 4K, and 16K more in the pack that
//      was sold for it. $9000-$BFFF is one address : reading it is the keyboard, and writing it the 6847's mode and the
//      sound. $E000 is BASIC, and it is at $C000 too.
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "mc10_machine.h"
#ifndef RUNTIME
#include "esp_heap_caps.h"
#endif

MC10MEMORY mc10Memory;
CPU6803STATE cpu6803;

//
//      Programs run in RAM, the ROM, and the 6803's own RAM. (One that runs from the chips would get nonsense.)
//
static inline __attribute__((always_inline)) uint8_t _Fetch(uint16_t address) {
    const uint8_t *page = mc10Memory.read[address >> 8];
    return (page != NULL) ? page[address & 0xFF] : (address < 0x100) ? mc10Memory.inside[address] : 0xFF;
}
static inline __attribute__((always_inline)) uint8_t _Read(uint16_t address) {
    const uint8_t *page = mc10Memory.read[address >> 8];
    return (page != NULL) ? page[address & 0xFF] : MC10ReadChip(address);
}
static inline __attribute__((always_inline)) void _Write(uint16_t address,uint8_t data) {
    uint8_t *page = mc10Memory.write[address >> 8];
    if (page != NULL) page[address & 0xFF] = data; else MC10WriteChip(address,data);
}

#define CPU_FETCH(cpu,address)      _Fetch(address)
#define CPU_READ(cpu,address)       _Read(address)
#define CPU_WRITE(cpu,address,data) _Write(address,data)
#include "cpu_execute.h"

static uint8_t *_Allocate(int size) {
    #ifdef RUNTIME
    return calloc(1,size);
    #else
    return heap_caps_calloc(1,size,MALLOC_CAP_8BIT | MALLOC_CAP_INTERNAL);
    #endif
}

bool MEMInitialise(void) {
    mc10Memory.ram = _Allocate(MC10_RAM_SIZE);
    mc10Memory.inside = _Allocate(256);mc10Memory.nothing = _Allocate(256);mc10Memory.nowhere = _Allocate(256);
    if (mc10Memory.ram == NULL || mc10Memory.inside == NULL || mc10Memory.nothing == NULL || mc10Memory.nowhere == NULL) return false;
    memset(mc10Memory.nothing,0xFF,256);
    return true;
}

/**
 * @brief      As it is when it is turned on : a pattern of 0 and $FF, as the chips have. And the map, which never changes.
 */
void MEMReset(void) {
    for (int i = 0;i < MC10_RAM_SIZE;i++) mc10Memory.ram[i] = (i & 0x80) ? 0xFF : 0;
    memset(mc10Memory.inside,0,256);
    const int end = MC10_RAM + MC10GetRAM() * 1024;
    for (int page = 0;page < 256;page++) {
        const int a = page << 8;
        const bool isRAM = a >= MC10_RAM && a < end,isChip = page == 0 || (a >= 0x9000 && a < 0xC000);
        uint8_t *ram = mc10Memory.ram + (a - MC10_RAM);
        mc10Memory.read[page] = isChip ? NULL : isRAM ? ram : (a >= 0xC000 && mc10Memory.rom != NULL) ? mc10Memory.rom + (a & (MC10_ROM_SIZE - 1)) : mc10Memory.nothing;
        mc10Memory.write[page] = isChip ? NULL : isRAM ? ram : mc10Memory.nowhere;
    }
}

uint8_t *MEMPointer(uint16_t address) {
    if (address < 0x100) return (address >= 0x80) ? mc10Memory.inside + address : NULL;
    const uint8_t *page = mc10Memory.read[address >> 8];
    return (page != NULL) ? (uint8_t *)page + (address & 0xFF) : NULL;
}
uint8_t MEMPeek(uint16_t address) { const uint8_t *p = MEMPointer(address);return (p != NULL) ? *p : 0xFF; }
void MEMPoke(uint16_t address,uint8_t data) {
    if (address >= 0x80 && address < 0x100) mc10Memory.inside[address] = data;
    else if (mc10Memory.write[address >> 8] != NULL) mc10Memory.write[address >> 8][address & 0xFF] = data;
}
