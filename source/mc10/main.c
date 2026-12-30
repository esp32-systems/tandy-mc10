// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      main.c
//      Purpose :   Tandy MC-10 emulator
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      Options, on the PC :
//
//          -ram <k>            4, or 20 : with the 16K pack
//          -load <file>        A tape (from the PC, not the storage), and start it
//          -tape <path>        A tape on the storage. If it isn't there, it is an empty one
//          -pad <n>            Which keys a gamepad presses, from 0, in the menu's order
//          -colours <n>        NTSC's false colours : 0 none, 1 or 2 which way round
//          -realtape           Tapes at their real speed
//          -turbo              The 6803 as fast as it will go
//          -speed <n>          Run at n times the speed, 1-16 ; 0 is flat out
//          -frames <n>         Run for n frames, then close
//          -screenshot <file>  Save the display (a PPM file on the PC) when it closes
//          -dump <file>        Save the RAM when it closes
//          -debug              Start stopped, in the debugger (Scroll Lock)
//          -type <text>        Type this once it has started. \n is ENTER
//

#include "mc10.h"
#include "mc10_machine.h"
#include "control_module.h"
#include "network_module.h"
#include "input.h"
#include "menu.h"
#ifdef CPU_DEBUGGER
#include "cpu_debugger.h"
#endif
#include <string.h>
#include <strings.h>
#include <stdlib.h>

#define FLAT_OUT_US     (14000)
#define REPORT_FRAMES   (500)
#define MOST_LOADED     (4 * 1024 * 1024)

static ROMFILE roms[MC10_ROMS + 1] = {                                              // In MC10ROM's order
    { "mc10.rom",MC10_ROM_SIZE },{ "mc6847_charset.bin",0x0118,true },{ NULL }
};

static int speed = -1;
static uint32_t framesWanted = 0;
static const char *pictureFile = NULL,*dumpFile = NULL;
static const char *typeText = NULL,*loadFile = NULL;
static bool startsTape = false;                                                     // -load had one.

#ifdef CPU_DEBUGGER
static uint8_t *_Pointer(int cpu,uint16_t a) { return MEMPointer(a); }
static uint8_t *_Physical(uint32_t a) { return (a < 0x10000) ? MEMPointer(a) : NULL; }

static void _Describe(int line,char *buffer,int size) {
    if (line == 0) snprintf(buffer,size,"Latch \t%02X           \tline  \t%d",mc10Latch,MC10Line());
    else snprintf(buffer,size,"Port 1\t%02X %02X        \tPort 2\t%02X %02X   \t(data, direction)",cpu6803.output[0],cpu6803.direction[0],
                  cpu6803.output[1],cpu6803.direction[1]);
}
static const DBGMACHINE debugged = { { &cpu6803,NULL },{ "6803",NULL },_Pointer,_Physical,_Describe,MC10Execute,MC10PressReset,CTLUpdate };
#endif

static void _Options(void) {
    for (int i = 0;i < COMArgumentCount();i++) {
        const char *option = COMArgument(i),*value = COMArgument(i + 1);
        #ifdef CPU_DEBUGGER
        if (strcmp(option,"-debug") == 0) DBGStartStopped();
        #endif
        if (strcmp(option,"-realtape") == 0) TPESetFast(false);
        if (strcmp(option,"-turbo") == 0) MC10SetTurbo(true);
        if (value == NULL) continue;
        if (strcmp(option,"-ram") == 0) MC10SetRAM(atoi(value));
        if (strcmp(option,"-pad") == 0) KEYSetPadKeys(atoi(value));
        if (strcmp(option,"-speed") == 0) speed = atoi(value);
        if (strcmp(option,"-frames") == 0) framesWanted = atoi(value);
        if (strcmp(option,"-screenshot") == 0) pictureFile = value;
        if (strcmp(option,"-dump") == 0) dumpFile = value;
        if (strcmp(option,"-colours") == 0) VDGSetFalseColours(atoi(value));
        if (strcmp(option,"-type") == 0) typeText = value;
        if (strcmp(option,"-load") == 0) loadFile = value;
        if (strcmp(option,"-tape") == 0 && !TPEInsert(value) && !TPENew(value)) LOG("%s can't be used",value);
    }
}

/**
 * @brief      -load : a tape, from the PC.
 */
static bool _Load(void) {
    FILE *f = fopen(loadFile,"rb");
    uint8_t *data = (f == NULL) ? NULL : malloc(MOST_LOADED);
    const int size = (data == NULL) ? 0 : (int)fread(data,1,MOST_LOADED,f);
    if (f != NULL) fclose(f);
    if (size == 0) { free(data);LOG("%s can't be loaded",loadFile);return false; }
    const char *name = strrchr(loadFile,'/');
    char where[FS_MAXFILENAMESIZE+1];
    snprintf(where,sizeof(where),"/%s",(name == NULL) ? loadFile : name + 1);
    startsTape = true;
    return TPEInsertData(where,data,size);
}

static bool _SavePicture(void) {
    FILE *f = fopen(pictureFile,"wb");
    if (f == NULL) { LOG("Can't write %s",pictureFile);return false; }
    VIDRedraw();MC10RunFrame(true);
    fprintf(f,"P6\n%d %d\n255\n",DSP_WIDTH,DSP_HEIGHT);
    const uint8_t *p = DSPGetFrameBuffer();
    for (int i = 0;i < DSP_WIDTH * DSP_HEIGHT;i++,p += 3) { fputc(p[2],f);fputc(p[1],f);fputc(p[0],f); }
    return fclose(f) == 0;
}

static bool _SaveMemory(void) {
    FILE *f = fopen(dumpFile,"wb");
    if (f == NULL) { LOG("Can't write %s",dumpFile);return false; }
    for (int a = 0;a < 0x10000;a++) fputc(MEMPeek(a),f);
    return fclose(f) == 0;
}

int MAINPROGRAM(void) {
    STGInitialise();
    DSPInitialise();
    HIDInitialise();
    SNDInitialise();
    NETInitialise();
    if (!MC10Initialise()) { LOG("Not enough memory");return 1; }
    CTLSetWaiting(true);
    if (!ROMLoad("tandy-mc10",roms,CTLUpdate)) return 1;
    CTLSetWaiting(false);
    MC10SetROMs(roms);
    if (AUDInitialise(SNDGetSampleFrequency())) SNDSetSource(AUDFill);
    INPInitialise();
    #ifdef CPU_DEBUGGER
    DBGSetMachine(&debugged);
    #endif
    SETSetVolume(SETGetVolume());
    SETLoad();
    _Options();
    if (loadFile != NULL && !_Load()) return 1;
    if (startsTape) INPStartTape(); else INPRestart();
    if (typeText != NULL) INPTypeWhenReady(typeText);
    if (speed >= 0) MC10SetSpeed(speed);
    LOG("MC-10 started");
    MC10STATISTICS *s = MC10GetStatistics(),last = *s;
    while (COMAppRunning()) {
        const uint64_t from = COMClockMicroseconds();
        bool enough = false;
        CTLUpdate();
        if (MENUpdate()) { COMUpdate();continue; }
        INPUpdate();
        while (MC10Update()) {
            INPFrame();
            enough = framesWanted != 0 && s->frames >= framesWanted;
            if (s->frames % REPORT_FRAMES == 0 && framesWanted == 0) {
                LOG("%d%% busy, %d of %d drawn, %dus out of step",
                    (int)((s->busy - last.busy) * 100 / ((uint64_t)REPORT_FRAMES * MC10FrameTime())),
                    (int)(s->drawn - last.drawn),REPORT_FRAMES,s->outOfStep);
                last = *s;
            }
            if (enough || !MC10IsFlatOut() || COMClockMicroseconds() - from >= FLAT_OUT_US) break;
        }
        if (enough) break;
        COMUpdate();
    }
    TPESave();
    if (pictureFile != NULL && !_SavePicture()) return 1;
    if (dumpFile != NULL && !_SaveMemory()) return 1;
    return 0;
}
