// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc10_machine.c
//      Purpose :   The machine : what is joined to the 6803, and a frame
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Port 1 is the keyboard's 8 rows, which are low to be looked at. Port 2 is the tape and the serial port :
//
//          0   out     The tape, and the serial port's data
//          1   in      SHIFT, CONTROL and BREAK, which are low when they are down
//          2   in      The serial port : 0 is ready
//          3   in      Its data
//          4   in      The tape
//
//      The 6847 has nothing that the 6803 can see : no interrupt, and no way to know where the picture has got to.
//

#include <string.h>
#include "common_module.h"
#include "mc10_machine.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif

#define PICTURE_LINES   (192)
#define BORDER_LINES    ((MC10_LINES - PICTURE_LINES) / 2)
#define BORDER_WIDTH    ((MC10_WIDTH - 256) / 2)
#define TURBO_MOST      (32)                                                        // Times as fast
#define SOUND_LEVEL     (90)                                                        // Of 255

#define P2_OUT          (0x01)
#define P2_KEYS         (0x02)
#define P2_BUSY         (0x04)
#define P2_TAPE         (0x10)

uint8_t mc10Latch = 0;
static ROMFILE *roms = NULL;                                                        // Those that main.c has

static int nextRAM = 20,ramNow = 20,lineNow = 0,owed = 0;
static int64_t clockNow = 0;                                                        // The MC-10's, at the end of this line
static int rest = 0;                                                                // Of the line, after what CPUExecute() was asked for
static bool turbo = false;
static int turboRate = 1,lineRate = 1;                                              // Times as fast, and in this line
static bool isDrawn = false,isFrameDone = false,wasHigh = true;

void MC10SetRAM(int k) { nextRAM = (k <= 4) ? 4 : 20; }
int MC10GetRAMWanted(void) { return nextRAM; }
int MC10GetRAM(void) { return ramNow; }
int64_t MC10Clock(void) { return clockNow; }
int64_t KEEPINRAM(MC10Now)(void) {
    const int left = rest + cpu6803.remaining;
    return clockNow - ((lineRate == 1) ? left : left / lineRate);
}
int MC10FrameTime(void) { return (int)((int64_t)MC10_FRAME * MC10_LINE * 1000000 / MC10_CLOCK); }
int MC10Line(void) { return lineNow; }

/**
 * @brief      Turbo : only the CPU is faster, and it has all the time there is. Not when a tape moves, as the CPU times that.
 */
void MC10SetTurbo(bool on) { turbo = on;turboRate = 1; }
bool MC10GetTurbo(void) { return turbo; }

/**
 * @brief      After a frame : change turbo's speed for what is left of the time.
 *
 * @param[in]  taken  Microseconds that the frame took
 * @param[in]  most   What it can take
 */
void MC10AdjustTurbo(int taken,int most) {
    if (!turbo || taken <= 0) return;
    int better = turboRate * most / taken;
    if (better > turboRate + 1) better = turboRate + 1;                             // Slowly up, but straight down.
    turboRate = (better < 1) ? 1 : (better > TURBO_MOST) ? TURBO_MOST : better;
}

void MC10SetROMs(ROMFILE *files) {
    roms = files;
    mc10Memory.rom = files[ROM_BASIC].data;
    VDGSetFont(files[ROM_VDG].data);
    VDGSetFalseColours(VDGGetFalseColours());
}

// *******************************************************************************************
//
//                                  The ports, and the latch
//
// *******************************************************************************************

static uint8_t _Strobe(void) { return cpu6803.output[0] | (uint8_t)~cpu6803.direction[0]; }

static uint8_t _Input(int port) {
    if (port == 1) return 0xFF;
    uint8_t pins = 0xFF & ~(P2_BUSY | P2_TAPE);
    if (KEYIsSpecial(_Strobe())) pins &= ~P2_KEYS;
    if (TPEIsHigh(MC10Now())) pins |= P2_TAPE;
    return pins;
}

static void _Changed(int port,uint8_t pins) {
    if (port == 1) { TPEKeyboard();return; }
    const bool isHigh = (pins & P2_OUT) != 0;
    if (isHigh == wasHigh) return;
    wasHigh = isHigh;
    TPERecord(isHigh,MC10Now());
}

uint8_t KEEPINRAM(MC10ReadChip)(uint16_t address) {
    if (address >= 0x100) return KEYRows(_Strobe()) | 0xC0;
    if (address >= 0x80) return CPUHasRAM(&cpu6803) ? mc10Memory.inside[address] : 0xFF;
    return (address < 0x20) ? CPUReadRegister(&cpu6803,address) : 0xFF;
}

void KEEPINRAM(MC10WriteChip)(uint16_t address,uint8_t data) {
    if (address >= 0x100) {
        mc10Latch = data;
        AUDSetLevel((data & MC10_SOUND) ? SOUND_LEVEL : 0,MC10Now());
    } else if (address >= 0x80) {
        if (CPUHasRAM(&cpu6803)) mc10Memory.inside[address] = data;
    } else if (address < 0x20) CPUWriteRegister(&cpu6803,address,data);
}

// *******************************************************************************************
//
//                                    Reset, and a frame
//
// *******************************************************************************************

bool MC10Initialise(void) { return MEMInitialise() && VIDInitialise(); }

void MC10PressReset(void) {
    CPUReset(&cpu6803);
    owed = 0;
}

void MC10Reset(void) {
    ramNow = nextRAM;
    memset(&cpu6803,0,sizeof(cpu6803));
    cpu6803.input = _Input;cpu6803.changed = _Changed;
    mc10Latch = 0;
    MEMReset();
    MC10PressReset();
    VIDRedraw();
}

/**
 * @brief      The next line begins, and what the 6847 draws in it.
 */
static void KEEPINRAM(_BeginLine)(void) {
    static MC10LINE l;
    if (++lineNow >= MC10_FRAME) { lineNow = 0;isFrameDone = true;KEYUpdate();TPEUpdate(clockNow); }
    if (lineNow == MC10_FIRST_LINE) VDGStart();
    const bool isPicture = lineNow >= MC10_FIRST_LINE && lineNow < MC10_FIRST_LINE + PICTURE_LINES;
    const int shown = lineNow - (MC10_FIRST_LINE - BORDER_LINES);
    if (isDrawn && shown >= 0 && shown < MC10_LINES) {
        l.line = shown;
        memset(l.pixels,VDGBorder(),MC10_WIDTH);
        if (isPicture) VDGLine(l.pixels + BORDER_WIDTH);
        VIDLine(&l);
    } else if (isPicture) VDGLine(NULL);
    lineRate = (turbo && !TPEIsMoving()) ? turboRate : 1;
    owed += MC10_LINE * lineRate;
    AUDAdvance(clockNow);
    clockNow += MC10_LINE;
}

/**
 * @brief      Run it for some cycles, or until its CPU reaches a breakpoint.
 *
 * @return     How many it ran. It can be a few more.
 */
int KEEPINRAM(MC10Execute)(int cycles) {
    int done = 0;
    while (done < cycles) {
        if (owed <= 0) _BeginLine();
        if (owed <= 0) continue;
        const int asked = (owed < cycles - done) ? owed : cycles - done;
        rest = owed - asked;
        const int ran = CPUExecute(&cpu6803,asked);
        owed -= ran;done += ran;
        rest = owed;
        if (cpu6803.breakHit) break;
    }
    return done;
}

/**
 * @brief      A frame ends when the first line of the next begins.
 */
void KEEPINRAM(MC10RunFrame)(bool draw) {
    #ifdef CPU_DEBUGGER
    DBGNewFrame();
    #endif
    const uint64_t before = cpu6803.totalCycles;
    isDrawn = draw;isFrameDone = false;
    while (!isFrameDone) {
        const int left = (MC10_FRAME - lineNow) * MC10_LINE;                        // (Nearly to its end, then line by line.)
        #ifdef CPU_DEBUGGER
        DBGExecute(left);
        if (!COMAppRunning()) break;
        #else
        MC10Execute(left);
        #endif
    }
    if (cpu6803.totalCycles > before) MC10GetStatistics()->cycles += cpu6803.totalCycles - before;
}
