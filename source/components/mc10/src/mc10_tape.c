// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc10_tape.c
//      Purpose :   Tapes : .c10 and .cas files, played and recorded as the signal
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A bit is one cycle : 2400Hz is a 1, and 1200Hz a 0. The low bit is first. A block is some $55, $3C, its type, its
//      length, its data, their sum, and a $55.
//
//      A .cas file has only the bytes. Most were made by emulators that caught the ROM's routines, so don't have the
//      silence, nor enough $55, that a real tape has at the start of a file, and where the motor stops. So they are put
//      back when it is put in. What isn't in blocks is played as it is : some programs have their own loaders.
//
//      The MC-10 can't stop a tape's motor : its user did, with the recorder's keys. So here it moves while a program looks
//      at it, and stops when the program does. The keys SHIFT, CONTROL and BREAK are read from the same port, so it is a run
//      of quick looks, with the keyboard's rows not changing.
//
//      Recording times the cycles that P20 makes, and keeps each block from its $3C, on whole bytes. The serial port
//      uses P20 too, but doesn't make what looks like a block.
//
//      (From coco-dragon's coco_tape.c.)
//

#include <stdlib.h>
#include <string.h>
#include "common_module.h"
#include "storage_module.h"
#include "mc10_machine.h"

#define CLOCK           (MC10_CLOCK)
#define HALF_ONE        (CLOCK / 4800)
#define HALF_ZERO       (CLOCK / 2400)
#define SILENCE         (CLOCK / 2)
#define LEADER          (128)                                                       // Bytes
#define MOST            (4 * 1024 * 1024)
#define SYNC            (0x3C)
#define FILL            (0x55)
#define ONE_BELOW       (CLOCK / 1700)                                              // A recorded cycle shorter than this is a 1
#define TOO_LONG        (CLOCK / 600)                                               // and longer than this isn't one
#define AFTER_BLOCK     (2)                                                         // Bytes from a block's sum to the next's leader
#define LEAST_FILLS     (4)                                                         // $55s seen, a bit at a time, before a block
#define LOOKS           (100)                                                       // In a run : it is being read
#define BETWEEN         (400)                                                       // The most cycles from one look to the next
#define PAUSE           (CLOCK / 5)                                                 // Without a look, or a change of P20 : it has stopped

static char where[FS_MAXFILENAMESIZE+1] = "";
static uint8_t *file = NULL,*tape = NULL;                                           // As it is in the file, and as it is played
static uint8_t *isGap = NULL;                                                       // A bit for each byte of tape : silence before it
static uint8_t *isBlock = NULL;                                                     // And for where each block's leader begins
static int extra = 0;                                                               // Bits of leader to play before going on
static int fileSize = 0,tapeSize = 0;
static bool isMotorOn = false,isChanged = false,isFast = true,isOnStorage = false;
static int64_t edge = 0,stopped = 0;                                                // When the signal next changes, or how long that was away
static int at = 0,bit = 0;                                                          // What is being played
static bool isHigh = false,isGapDone = false;
static char command[24];
static int looks = 0;                                                               // In this run
static int64_t lastLook = -CLOCK,lastRead = -CLOCK,lastWritten = -CLOCK;

const char *TPEWhere(void) { return where; }
int TPEPercent(void) { return (tapeSize == 0) ? 0 : (int)((int64_t)at * 100 / tapeSize); }
void TPESetFast(bool on) { isFast = on; }
bool TPEGetFast(void) { return isFast; }

// *******************************************************************************************
//
//                                  From the file to the tape
//
// *******************************************************************************************

/**
 * @brief      Find a block, which may not be on whole bytes.
 *
 * @param      offset  Where to look from, and then the byte after it
 * @param      block   Its type, length, data and sum
 * @param      fill    How many $55 were before it
 *
 *             Some games have a sum that is wrong on purpose. It is still a block if another comes after it.
 *
 * @return     Its bytes, or 0 if there isn't one next
 */
static int _FindBlock(const uint8_t *d,int size,int *offset,uint8_t *block,int *fill) {
    uint32_t bits = 0;
    int phase = -1,count = 0;
    uint8_t sum = 0;
    *fill = 0;
    for (int i = *offset;i < size;i++) {
        bits |= (uint32_t)d[i] << 8;
        for (int b = 0;b < 8;b++) {
            bits >>= 1;
            const uint8_t byte = bits & 0xFF;
            if (phase < 0) {
                if (byte == SYNC) phase = b; else if (byte == FILL) (*fill)++;
                continue;
            }
            if (b != phase) continue;
            block[count++] = byte;
            if (count < 3 || count < block[1] + 3) { sum += byte;continue; }
            if (byte != sum) {
                const uint32_t after = (i + 2 < size) ? d[i + 1] | (d[i + 2] << 8) : 0;
                const uint8_t next = ((after << 8) | d[i]) >> (b + 1);
                if ((next != FILL && next != SYNC) || (block[0] != 1 && block[0] != 0xFF)) return 0;
            }
            *offset = i + 1;
            return count;
        }
    }
    return 0;
}

static void _MakeCommand(const uint8_t *block) {                                    // The first file's name block
    if (command[0] == '\0') strcpy(command,(block[2 + 8] == 2) ? "CLOADM:EXEC\n" : "CLOAD\n");
}

/**
 * @brief      Make the tape from the file.
 */
static bool _MakeTape(void) {
    uint8_t block[260];
    int offset = 0,count,fill,last = -1;
    const int most = fileSize + (fileSize / 3 + 2) * 4 + (LEADER + 2) * 512;
    free(tape);free(isGap);free(isBlock);
    tape = malloc(most);isGap = calloc(1,most / 8 + 1);isBlock = calloc(1,most / 8 + 1);
    tapeSize = 0;at = bit = extra = 0;isGapDone = false;command[0] = '\0';
    if (tape == NULL || isGap == NULL || isBlock == NULL) { tapeSize = 0;return false; }
    while (tapeSize + LEADER + 270 < most && (count = _FindBlock(file,fileSize,&offset,block,&fill)) != 0) {
        if (last <= 0 || last == 0xFF || block[0] == 0) {                           // The motor stops here.
            isGap[tapeSize >> 3] |= 1 << (tapeSize & 7);
            fill = LEADER;
        } else fill = (fill / 4 > LEADER) ? LEADER : fill / 4;                 // (It is found every second bit.)
        isBlock[tapeSize >> 3] |= 1 << (tapeSize & 7);
        memset(tape + tapeSize,FILL,fill + 1);tapeSize += fill + 1;
        tape[tapeSize++] = SYNC;
        memcpy(tape + tapeSize,block,count);tapeSize += count;
        tape[tapeSize++] = FILL;
        if (block[0] == 0 && count >= 15) _MakeCommand(block);
        last = block[0];
    }
    const int left = (fileSize - offset < most - tapeSize) ? fileSize - offset : most - tapeSize;
    if (left > 0) { memcpy(tape + tapeSize,file + offset,left);tapeSize += left; }
    return true;
}

const char *TPECommand(void) { return command; }

// *******************************************************************************************
//
//                                          The file
//
// *******************************************************************************************

void TPESave(void) {
    if (!isChanged || !isOnStorage) return;                                         // (One from -load isn't changed.)
    isChanged = false;
    const int32_t h = FSOpenMode(where,FSMODE_WRITE | FSMODE_CREATE);
    if (h < 0 || FSWrite(h,file,fileSize) != fileSize) LOG("%s can't be written",where);
    if (h >= 0) FSClose(h);
}

static void _TakeOut(void) {
    TPESave();
    free(file);file = NULL;fileSize = 0;tapeSize = 0;at = bit = 0;where[0] = '\0';command[0] = '\0';
}

bool TPEInsertData(const char *name,uint8_t *new,int size) {
    if (size > MOST) { free(new);return false; }
    _TakeOut();
    file = new;fileSize = size;isChanged = isOnStorage = false;
    snprintf(where,sizeof(where),"%s",name);
    return _MakeTape();
}

bool TPEInsert(const char *name) {
    if (name[0] == '\0') { _TakeOut();return true; }
    const int32_t h = FSOpenMode((char *)name,FSMODE_READ);
    const int32_t size = (h < 0) ? 0 : FSSize(h);
    uint8_t *new = (size > 0 && size <= MOST) ? malloc(size) : NULL;
    const bool isRead = new != NULL && FSRead(h,new,size) == size;
    if (h >= 0) FSClose(h);
    if (!isRead) { free(new);return false; }
    return isOnStorage = TPEInsertData(name,new,size);
}

bool TPENew(const char *name) {
    uint8_t *new = malloc(1);
    return isOnStorage = new != NULL && TPEInsertData(name,new,0);
}

void TPERewind(void) { at = bit = extra = 0;isGapDone = isHigh = false;stopped = 0; }

// *******************************************************************************************
//
//                                      Playing
//
// *******************************************************************************************

/**
 * @brief      The motor starts. If this is between two blocks, there is a leader to find before the next : some loaders stop
 *             after every block, and the file has none there.
 */
static void _AddLeader(void) {
    for (int p = at + AFTER_BLOCK;p >= 0 && p > at - LEADER;p--) {
        if (p >= tapeSize) continue;
        if (isBlock[p >> 3] & (1 << (p & 7))) {
            if (!(isGap[p >> 3] & (1 << (p & 7)))) { at = p;bit = 0;isHigh = false;extra = LEADER * 8; }
            return;
        }
        if (p <= at && tape[p] != FILL && p != at) return;                          // In the middle of one
    }
}

static void _SetMotor(bool on,int64_t now) {
    if (on == isMotorOn) return;
    isMotorOn = on;
    if (on && extra == 0) _AddLeader();
    if (on) edge = now + stopped; else stopped = (edge > now) ? edge - now : 0;
}

static bool _IsWriting(int64_t now) { return now - lastWritten < PAUSE; }
bool TPEIsMoving(void) { return where[0] != '\0' && ((isMotorOn && at < tapeSize) || _IsWriting(MC10Clock())); }

/**
 * @brief      The next half of a cycle, or a silence.
 */
static void _Next(void) {
    if (!isHigh) {                                                                  // A new bit
        if (bit == 0 && !isGapDone && (isGap[at >> 3] & (1 << (at & 7)))) { isGapDone = true;edge += SILENCE;return; }
        isGapDone = true;isHigh = true;
    } else {
        isHigh = false;
    }
    if (extra > 0) {
        edge += (extra & 1) ? HALF_ZERO : HALF_ONE;
        if (!isHigh) extra--;
        return;
    }
    edge += (tape[at] & (1 << bit)) ? HALF_ONE : HALF_ZERO;
    if (!isHigh && ++bit == 8) { bit = 0;at++;isGapDone = false; }
}

void TPEKeyboard(void) { looks = 0; }

bool TPEIsHigh(int64_t now) {
    if (tapeSize == 0) return false;
    looks = (now - lastLook < BETWEEN) ? looks + 1 : 0;
    lastLook = now;
    if (looks >= LOOKS) { lastRead = now;_SetMotor(true,now); }
    if (!isMotorOn) return isHigh;
    while (edge <= now && at < tapeSize) _Next();
    return isHigh;
}

// *******************************************************************************************
//
//                                      Recording
//
// *******************************************************************************************

static void _Append(const uint8_t *d,int count) {
    static int room = 0;
    if (fileSize + count > room || !isChanged) {
        room = fileSize + count + 4096;
        uint8_t *new = realloc(file,room);
        if (new == NULL) return;
        file = new;
    }
    memcpy(file + fileSize,d,count);fileSize += count;
    isChanged = true;
}

static int bits = 0,count = 0,fills = 0;
static bool isInBlock = false;
static int64_t began = 0;

/**
 * @brief      It has stopped : what was recorded can be played.
 */
static void _EndRecording(void) {
    if (isInBlock) {
        const int end = fileSize;
        isInBlock = false;
        _MakeTape();
        at = tapeSize;fileSize = end;
    }
    fills = bits = 0;began = 0;
}

/**
 * @brief      P20 has changed. A cycle starts where it rises.
 */
void TPERecord(bool isRise,int64_t now) {
    if (where[0] == '\0' || !isRise) return;
    const int64_t cycle = now - began;
    began = now;
    if (cycle > TOO_LONG) return;
    bits = (bits >> 1) | ((cycle < ONE_BELOW) ? 0x80 : 0);
    if (!isInBlock) {
        if (bits == FILL) fills++; else if (bits != (FILL ^ 0xFF) && bits != SYNC && fills < LEAST_FILLS) fills = 0;
        if (fills >= LEAST_FILLS) lastWritten = now;
        if (bits == SYNC && fills >= LEAST_FILLS) {                                 // Whole bytes from here
            uint8_t leader[LEADER];
            const int n = (fills / 4 >= LEADER) ? LEADER : fills / 4 + 1;
            memset(leader,FILL,n);
            _Append(leader,n);
            const uint8_t sync = SYNC;
            _Append(&sync,1);
            isInBlock = true;count = 0;
        }
        return;
    }
    lastWritten = now;
    if (++count == 8) {
        const uint8_t byte = bits;
        count = 0;
        _Append(&byte,1);
    }
}

/**
 * @brief      Each frame : has the program finished with it ? What was recorded is saved a second later.
 */
void TPEUpdate(int64_t now) {
    static int quiet = 0;
    if (isMotorOn && now - lastRead > PAUSE) _SetMotor(false,now);
    if (isInBlock && !_IsWriting(now)) _EndRecording();
    quiet = TPEIsMoving() ? 0 : quiet + 1;
    if (quiet == 60) TPESave();
}
