// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc10_vdg.c
//      Purpose :   The 6847 : text, semigraphics, and all its graphics modes
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      It makes a line at a time. (From coco-dragon's coco_vdg.c, where a SAM gives it the addresses. Here it has its own,
//      from $4000, as its mode says.)
//
//      GM2 is joined to INT/EXT too, so in text it is semigraphics 6, and a character without bit 7 is an external one : its
//      own bits are the picture, in every line.
//

#include <string.h>
#include "common_module.h"
#include "mc10_machine.h"

#define ROWS            (12)                                                        // Lines in a character
#define FONT_FIRST      (3)                                                         // The first with something in it
#define FONT_ROWS       (7)

//
//      The characters, 5 x 7, in the chip's order : @ A-Z [ \ ] up left, then space to ?. They look as the chip's do, but aren't
//      its ROM. If that is there (mc6847_charset.bin), it is used.
//
static const uint8_t ourFont[64][FONT_ROWS] = {
    {14,17,1,13,21,21,14},{4,10,17,17,31,17,17},{30,9,9,14,9,9,30},{14,17,16,16,16,17,14},{30,9,9,9,9,9,30},{31,16,16,30,16,16,31},
    {31,16,16,30,16,16,16},{15,16,16,19,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},{1,1,1,1,17,17,14},{17,18,20,24,20,18,17},
    {16,16,16,16,16,16,31},{17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{31,17,17,17,17,17,31},{30,17,17,30,16,16,16},{14,17,17,17,21,18,13},
    {30,17,17,30,20,18,17},{14,17,8,4,2,17,14},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},{17,17,17,10,10,4,4},{17,17,17,21,21,27,17},
    {17,17,10,4,10,17,17},{17,17,10,4,4,4,4},{31,1,2,4,8,16,31},{28,16,16,16,16,16,28},{16,16,8,4,2,1,1},{7,1,1,1,1,1,7},
    {4,14,21,4,4,4,4},{0,4,8,31,8,4,0},
    {0,0,0,0,0,0,0},{4,4,4,4,4,0,4},{10,10,10,0,0,0,0},{10,10,27,0,27,10,10},{4,15,16,14,1,30,4},{25,25,2,4,8,19,19},
    {8,20,20,8,21,18,13},{12,12,12,0,0,0,0},{4,8,16,16,16,8,4},{4,2,1,1,1,2,4},{0,4,14,31,14,4,0},{0,4,4,31,4,4,0},
    {0,0,0,24,24,8,16},{0,0,0,31,0,0,0},{0,0,0,0,0,24,24},{1,1,2,4,8,16,16},{12,18,18,18,18,18,12},{4,12,4,4,4,4,14},
    {14,17,1,14,16,16,31},{14,17,1,6,1,17,14},{2,6,10,31,2,2,2},{31,16,30,1,1,17,14},{14,16,16,30,17,17,14},{31,1,2,4,8,16,16},
    {14,17,17,14,17,17,14},{14,17,17,15,1,1,14},{0,12,12,0,12,12,0},{12,12,0,12,12,4,8},{2,4,8,16,8,4,2},{0,0,31,0,31,0,0},
    {8,4,2,1,2,4,8},{12,18,2,4,4,0,4}
};

static uint8_t font[64][ROWS];
static uint16_t address;                                                            // The row's, from $4000
static int repeats,row;                                                             // Times that it has been shown, and the line of a character

/**
 * @brief      Use the chip's own characters. It has a bit of 64 characters in each 8 bytes, a column at a time from the right.
 */
void VDGSetFont(const uint8_t *rom) {
    memset(font,0,sizeof(font));
    for (int c = 0;c < 64;c++) for (int r = 0;r < FONT_ROWS;r++) {
        uint8_t bits = 0;
        for (int x = 0;x < 5 && rom != NULL;x++)
            if (rom[(4 - x) * FONT_ROWS * 8 + r * 8 + (c >> 3)] & (0x80 >> (c & 7))) bits |= 0x10 >> x;
        font[c][FONT_FIRST + r] = ((rom != NULL) ? bits : ourFont[c][r]) << 1;
    }
}

void VDGStart(void) { address = repeats = row = 0; }

uint8_t VDGBorder(void) {
    if (!(mc10Latch & MC10_GRAPHICS)) return VDG_BLACK;
    return (mc10Latch & MC10_COLOURS) ? VDG_BUFF : VDG_GREEN;
}

/**
 * @brief      What is there. Without the 16K pack there is nothing after the first 4K.
 */
static inline const uint8_t *_Row(void) { return (mc10Memory.read[(MC10_RAM + address) >> 8] == mc10Memory.nothing) ? mc10Memory.nothing : mc10Memory.ram + address; }

//
//      Four pixels at a time : each bit of a nibble, as a byte of a word (the first pixel is the lowest).
//
static const uint32_t masks[16] = {
    0x00000000,0xFF000000,0x00FF0000,0xFFFF0000,0x0000FF00,0xFF00FF00,0x00FFFF00,0xFFFFFF00,
    0x000000FF,0xFF0000FF,0x00FF00FF,0xFFFF00FF,0x0000FFFF,0xFF00FFFF,0x00FFFFFF,0xFFFFFFFF
};
#define FOUR(c)         ((c) * 0x01010101u)
#define NIBBLE(n,on,off) ((off) ^ (masks[n] & ((on) ^ (off))))

//
//      On an NTSC television two pixels are one cycle of the colour, so in the mode with 256, in white, one alone is blue or
//      red, by whether it is odd. Which is which changes each time that a real one is turned on, and many games ask.
//      For each four pixels, with the ones each side : the four colours.
//
static uint32_t falseColours[64];
static int whichWay = 1;

void VDGSetFalseColours(int which) {
    whichWay = which;
    for (int n = 0;n < 64;n++) {
        uint8_t to[4];
        for (int x = 0;x < 4;x++) {
            const int left = (n >> (5 - x)) & 1,here = (n >> (4 - x)) & 1,right = (n >> (3 - x)) & 1;
            const int odd = (here ? x : x + 1) & 1;
            const bool isWhite = here && (left || right),isBlack = !here && !(left && right);
            to[x] = isWhite ? VDG_BUFF : isBlack ? VDG_BLACK : (odd == (which == 1)) ? VDG_FALSE_BLUE : VDG_FALSE_RED;
        }
        memcpy(&falseColours[n],to,4);
    }
}
int VDGGetFalseColours(void) { return whichWay; }

static void KEEPINRAM(_FalseLine)(uint32_t *to,const uint8_t *from,int bytes) {
    uint32_t bits = 0;                                                              // The last pixel, then these 8, then the next byte
    uint8_t d = from[0];
    for (int i = 1;i <= bytes;i++) {
        const uint8_t next = (i < bytes) ? from[i] : 0;
        bits = (bits << 8) | d;
        const uint32_t all = (bits << 1) | (next >> 7);                             // Bit 9 is the last, 8-1 these, and 0 the next.
        *to++ = falseColours[(all >> 4) & 63];*to++ = falseColours[all & 63];
        d = next;
    }
}

static void KEEPINRAM(_Text)(uint32_t *to,const uint8_t *from) {
    const bool isOther = (mc10Latch & MC10_COLOURS) != 0,isSix = (mc10Latch & MC10_GM2) != 0;
    const uint32_t textOn = FOUR(isOther ? VDG_TEXT_ORANGE : VDG_GREEN),textOff = FOUR(isOther ? VDG_DARK_ORANGE : VDG_DARK_GREEN);
    const int shift = isSix ? (2 - row / 4) * 2 : (row < 6) ? 2 : 0;
    for (int i = 0;i < 32;i++,to += 2) {
        const uint8_t d = from[i];
        if (d & 0x80) {                                                             // Blocks : 2 x 2, or 2 x 3
            const uint32_t on = FOUR(isSix ? (isOther ? VDG_BUFF : VDG_GREEN) + ((d >> 6) & 3) : (d >> 4) & 7),off = FOUR(VDG_BLACK);
            to[0] = ((d >> shift) & 2) ? on : off;to[1] = ((d >> shift) & 1) ? on : off;
        } else {
            const uint8_t bits = (isSix ? d : font[d & 0x3F][row]) ^ ((d & 0x40) ? 0xFF : 0);
            to[0] = NIBBLE(bits >> 4,textOn,textOff);to[1] = NIBBLE(bits & 15,textOn,textOff);
        }
    }
}

/**
 * @brief      The next line.
 */
void KEEPINRAM(VDGLine)(uint8_t *to) {
    static const uint8_t lines[8] = { 3,3,3,2,2,1,1,1 };                            // That each row of a graphics mode is shown for
    const int mode = ((mc10Latch & MC10_GM2) ? 4 : 0) | ((mc10Latch & MC10_GM1) ? 2 : 0) | ((mc10Latch & MC10_GM0) ? 1 : 0);
    const bool isGraphics = (mc10Latch & MC10_GRAPHICS) != 0,isTwo = (mode & 1) != 0;
    const int bytes = (isGraphics && (mode == 0 || (isTwo && mode != 7))) ? 16 : 32;
    if (to != NULL && !isGraphics) _Text((uint32_t *)to,_Row());
    if (to != NULL && isGraphics) {
        const bool isOther = (mc10Latch & MC10_COLOURS) != 0;
        const int width = (isTwo ? 1 : 2) * (32 / bytes);                           // Of a pixel
        const uint8_t base = isOther ? VDG_BUFF : VDG_GREEN;
        const uint32_t on = FOUR(isOther ? VDG_BUFF : VDG_GREEN),off = FOUR(VDG_BLACK);
        const uint8_t *from = _Row();
        uint32_t *out = (uint32_t *)to;
        if (mode == 7 && isOther && whichWay != 0) _FalseLine(out,from,32);
        else for (int i = 0;i < bytes;i++) {
            const uint8_t d = from[i];
            if (isTwo && width == 1) {
                out[0] = NIBBLE(d >> 4,on,off);out[1] = NIBBLE(d & 15,on,off);out += 2;
            } else if (isTwo) {                                                     // Each bit twice
                for (int s = 6;s >= 0;s -= 2) { const int two = (d >> s) & 3;*out++ = NIBBLE((two & 2) * 6 | (two & 1) * 3,on,off); }
            } else if (width == 4) {
                for (int s = 6;s >= 0;s -= 2) *out++ = FOUR(base + ((d >> s) & 3));
            } else {
                for (int s = 4;s >= 0;s -= 4) *out++ = (base + ((d >> (s + 2)) & 3)) * 0x0101u | (base + ((d >> s) & 3)) * 0x01010000u;
            }
        }
    }
    if (++repeats >= (isGraphics ? lines[mode] : ROWS)) { repeats = 0;address += bytes; }
    if (++row == ROWS) row = 0;
}
