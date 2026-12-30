// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc10_machine.h
//      Purpose :   The Tandy MC-10
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "cpu_module.h"
#include "roms_module.h"

#define MC10_CLOCK      (894886)                                                    // Hz : 3.579545MHz / 4
#define MC10_LINE       (57)                                                        // Cycles
#define MC10_FRAME      (262)                                                       // Lines
#define MC10_FIRST_LINE (38)                                                        // Of the picture
#define MC10_MAX_SPEED  (16)
#define MC10_WIDTH      (320)                                                       // What is shown : 256 x 192, and some of the border
#define MC10_LINES      (240)
#define MC10_RAM        (0x4000)                                                    // Where it starts
#define MC10_RAM_SIZE   (0x5000)                                                    // The most : 4K, and 16K more
#define MC10_ROM_SIZE   (0x2000)
#define MC10_SCREEN     (MC10_RAM)                                                  // Text, 32 x 16

#define MC10_GRAPHICS   (0x20)                                                      // The latch at $BFFF : the 6847's A/G,
#define MC10_COLOURS    (0x40)                                                      // CSS,
#define MC10_GM0        (0x10)
#define MC10_GM1        (0x08)
#define MC10_GM2        (0x04)                                                      // and GM2, which is INT/EXT too
#define MC10_SOUND      (0x80)

typedef enum { ROM_BASIC,ROM_VDG,MC10_ROMS } MC10ROM;                               // In the order that MC10SetROMs() has them

typedef struct {
    uint8_t *ram;                                                                   // From $4000
    uint8_t *inside;                                                                // $0000-$00FF : the 6803's own RAM is the second half
    const uint8_t *read[256];                                                       // Each 256 bytes. NULL is what has to be looked at closely
    uint8_t *write[256];
    uint8_t *nothing,*nowhere;                                                      // Reads as $FF ; writes are lost
    const uint8_t *rom;
} MC10MEMORY;

extern MC10MEMORY mc10Memory;
extern CPU6803STATE cpu6803;
extern uint8_t mc10Latch;

typedef struct {                                                                    // A line to be drawn
    uint32_t line;
    uint8_t pixels[MC10_WIDTH];                                                     // VDG_xxx. (Written in words.)
} MC10LINE;

typedef struct {
    uint64_t cycles,busy;                                                           // CPU cycles, and microseconds
    uint32_t frames,drawn;
    int outOfStep;                                                                  // With the display, microseconds. -1 : not kept
} MC10STATISTICS;

//      mc10_machine.c
bool MC10Initialise(void);                                                          // false if there isn't enough memory
void MC10SetROMs(ROMFILE *roms);                                                    // In MC10ROM's order, before MC10Reset()
void MC10Reset(void);                                                               // Turn it off, and on
void MC10PressReset(void);                                                          // The button
void MC10SetRAM(int k);                                                             // 4 or 20, from the next reset
int MC10GetRAMWanted(void);                                                         // What was set,
int MC10GetRAM(void);                                                               // and what there is now
void MC10RunFrame(bool draw);
int MC10Execute(int cycles);                                                        // Less than a frame, for the debugger
int64_t MC10Clock(void);                                                            // Cycles since the start, at the end of this line,
int64_t MC10Now(void);                                                              // and now, for a chip that the CPU is using
int MC10FrameTime(void);                                                            // Microseconds
int MC10Line(void);
uint8_t MC10ReadChip(uint16_t address);                                             // Where mc10Memory.read is NULL
void MC10WriteChip(uint16_t address,uint8_t data);
void MC10SetTurbo(bool on);                                                         // The 6803 has all the time there is
bool MC10GetTurbo(void);
void MC10AdjustTurbo(int taken,int most);                                           // After a frame, microseconds
//      mc10_memory.c
bool MEMInitialise(void);
void MEMReset(void);
uint8_t MEMPeek(uint16_t address);                                                  // As the CPU sees it, but not the chips
void MEMPoke(uint16_t address,uint8_t data);
uint8_t *MEMPointer(uint16_t address);                                              // For the debugger. NULL for the chips
//      mc10_vdg.c
enum { VDG_GREEN,VDG_YELLOW,VDG_BLUE,VDG_RED,VDG_BUFF,VDG_CYAN,VDG_MAGENTA,VDG_ORANGE,VDG_BLACK,VDG_DARK_GREEN,VDG_DARK_ORANGE,VDG_TEXT_ORANGE,VDG_FALSE_BLUE,VDG_FALSE_RED,
       VDG_COLOURS };
void VDGSetFont(const uint8_t *rom);                                                // The chip's own (280 bytes), or NULL for ours
void VDGStart(void);                                                                // The first line of the picture is next
void VDGLine(uint8_t *pixels);                                                      // 256 of them, on a word, or NULL to only count
uint8_t VDGBorder(void);
void VDGSetFalseColours(int which);                                                 // 0 none, 1 or 2 which way round
int VDGGetFalseColours(void);
//      mc10_sound.c
bool AUDInitialise(int sampleRate);
void AUDSetLevel(int level,int64_t now);                                            // 0-255, from now
void AUDAdvance(int64_t now);
void AUDFill(int16_t *stereo,int frames);
//      mc10_tape.c
bool TPEInsert(const char *name);                                                   // A .c10 or .cas file on the storage, or "" for none
bool TPEInsertData(const char *name,uint8_t *data,int size);                        // Or one that has been read (freed here)
bool TPENew(const char *name);                                                      // An empty one. The file is made when something is recorded
const char *TPEWhere(void);
int TPEPercent(void);
void TPERewind(void);
const char *TPECommand(void);                                                       // What to type to load what is on it
bool TPEIsMoving(void);                                                             // The program is reading or writing one.
bool TPEIsHigh(int64_t now);                                                        // The signal, for a program that reads it
void TPEKeyboard(void);                                                             // The keyboard is being looked at, so it isn't.
void TPERecord(bool isHigh,int64_t now);                                            // P20 has changed.
void TPEUpdate(int64_t now);                                                        // Each frame
void TPESave(void);                                                                 // What was recorded
void TPESetFast(bool on);                                                           // Flat out while it moves
bool TPEGetFast(void);
//      mc10_run.c
bool MC10Update(void);                                                              // Run a frame, if it is time for one
void MC10SetSpeed(int times);                                                       // 0 is flat out
int MC10GetSpeed(void);
bool MC10IsFlatOut(void);                                                           // It is, or a tape is loading
void MC10Pause(bool on);
bool MC10IsPaused(void);
void MC10RunFrames(uint32_t frames);                                                // Then pause
uint32_t MC10FramesLeft(void);
void MC10DrawNextFrame(void);
MC10STATISTICS *MC10GetStatistics(void);
//      mc10_video.c
bool VIDInitialise(void);
bool VIDReady(void);                                                                // The last frame has all been drawn
void VIDFlush(void);                                                                // Wait until it has
void VIDRedraw(void);                                                               // All of the next
void VIDLine(const MC10LINE *l);
void VIDFrame(void);                                                                // One has ended
//      mc10_keyboard.c
void KEYUpdate(void);                                                               // Once a frame
void KEYType(const char *text);                                                     // $03 in it is BREAK
bool KEYIsTyping(void);
enum { JOY_LEFT = 1,JOY_RIGHT = 2,JOY_UP = 4,JOY_DOWN = 8,JOY_BUTTON = 16,JOY_BUTTON2 = 32 };
void KEYSetPad(uint8_t bits);                                                       // From a gamepad : JOY_xxx
void KEYHoldPad(uint8_t bits);                                                      // From control.py
void KEYSetPadKeys(int which);                                                      // Which keys a gamepad presses
int KEYGetPadKeys(void);
int KEYPadChoices(void);
const char *KEYPadName(int which);
uint8_t KEYRows(uint8_t strobe);                                                    // What $BFFF reads, for what port 1 has low : 6 bits,
bool KEYIsSpecial(uint8_t strobe);                                                  // and SHIFT, CONTROL or BREAK, for P21.
