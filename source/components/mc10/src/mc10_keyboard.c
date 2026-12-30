// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      mc10_keyboard.c
//      Purpose :   The keyboard : 8 rows of 6, and typing by itself
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************
//
//      A row is a bit of port 1, and $BFFF has its 6 keys. CONTROL, BREAK and SHIFT are a seventh in rows 0, 2 and 7,
//      and go to P21. A key here is its row, and 8 times which of the 7 it is.
//
//      Characters are where the PC's keyboard has them, but for those over the digits, which are the MC-10's.
//
//          Esc BREAK       Ctrl CONTROL        [ is @
//          The arrows, and Backspace, are CONTROL and A, S, W and Z, which are the MC-10's.
//
//      It has no joysticks. A gamepad, and the number pad with 0 and the point for its buttons, press keys : which ones is
//      chosen in the menu, as games differ.
//

#include <string.h>
#include "common_module.h"
#include "mc10_machine.h"
#include "keyboard_module.h"
#include "usb_keycodes.h"

#define QUIET           (15)                                                        // Frames
#define S               (0x40)                                                      // With SHIFT,
#define C               (0x80)                                                      // and with CONTROL
#define SAME            (0xFF)                                                      // Shifted, it is the same key with SHIFT
#define LETTER(c)       ((c) - '@')

enum { K_ENTER = 30,K_SPACE,K_0,K_COLON = 42,K_SEMICOLON,K_COMMA,K_MINUS,K_DOT,K_SLASH,K_CONTROL,K_BREAK = 50,K_SHIFT = 55 };

static const struct { uint8_t key,code,shifted; } keyMap[] = {
    { KEY_ENTER,K_ENTER,SAME },{ KEY_KPENTER,K_ENTER,SAME },{ KEY_ESC,K_BREAK,SAME },{ KEY_SPACE,K_SPACE,SAME },
    { KEY_BACKSPACE,LETTER('A') | C,SAME },{ KEY_LEFT,LETTER('A') | C,SAME },{ KEY_RIGHT,LETTER('S') | C,SAME },
    { KEY_UP,LETTER('W') | C,SAME },{ KEY_DOWN,LETTER('Z') | C,SAME },
    { KEY_LEFTBRACE,LETTER('@'),SAME },{ KEY_COMMA,K_COMMA,SAME },{ KEY_DOT,K_DOT,SAME },{ KEY_SLASH,K_SLASH,SAME },
    { KEY_SEMICOLON,K_SEMICOLON,K_COLON },{ KEY_APOSTROPHE,(K_0 + 7) | S,(K_0 + 2) | S },{ KEY_MINUS,K_MINUS,SAME },
    { KEY_EQUAL,K_MINUS | S,K_SEMICOLON | S },{ KEY_KPASTERISK,K_COLON | S,SAME },{ KEY_KPPLUS,K_SEMICOLON | S,SAME },
    { KEY_LEFTCTRL,K_CONTROL,SAME },{ KEY_RIGHTCTRL,K_CONTROL,SAME }
};

static uint8_t rows[8];                                                             // What is down : bit 6 is the seventh key
static volatile uint8_t held = 0,pad = 0;

// *******************************************************************************************
//
//                                          Typing
//
// *******************************************************************************************

#define DOWN_FRAMES     (4)
#define KEY_FRAMES      (8)
#define LOOKING         (8)                                                         // Looks at the keyboard in a frame : BASIC has 16 when it waits for a key, and 2 when it is busy.
#define BUSY_MOST       (1800)                                                      // Frames to wait for it, after ENTER. A program may look in some other way.

static char typing[512];
static int typeAt = -1,typeFrame = 0;                                               // -1 : not typing
static int looks = 0,looking = 0,busy = 0;                                          // In this frame ; frames that it has been waiting for a key ; and frames since ENTER

void KEYType(const char *text) {
    strncpy(typing,text,sizeof(typing) - 1);
    typeAt = typeFrame = 0;
}
bool KEYIsTyping(void) { return typeAt >= 0; }

static int _Code(char c) {
    if (c >= 'a' && c <= 'z') c -= 32;
    if (c >= '@' && c <= 'Z') return LETTER(c);
    if (c == '\n') return K_ENTER;
    if (c == ' ') return K_SPACE;
    if (c == 3) return K_BREAK;
    if (c >= '0' && c <= ';') return K_0 + c - '0';
    if (c >= ',' && c <= '/') return K_COMMA + c - ',';
    if (c >= '!' && c <= '+') return (K_0 + 1 + c - '!') | S;
    return (c >= '<' && c <= '?') ? (K_COMMA + c - '<') | S : -1;
}

/**
 * @return     The key that is being typed, or -1
 */
static int _Typed(void) {
    if (typeAt < 0) return -1;
    const char c = typing[typeAt];
    if (c == '\0') { typeAt = -1;return -1; }
    const int code = (typeFrame < DOWN_FRAMES) ? _Code(c) : -1;
    if (++typeFrame < KEY_FRAMES) return code;
    if (c == '\n' && typeFrame == KEY_FRAMES) looking = busy = 0;                   // BASIC has the line, and misses keys until it is done.
    if (c == '\n' && looking < KEY_FRAMES / 2 && ++busy < BUSY_MOST) return -1;
    typeFrame = 0;typeAt++;
    return code;
}

// *******************************************************************************************
//
//                                      What is pressed
//
// *******************************************************************************************

static const struct { const char *name;uint8_t left,right,up,down,button,button2; } padKeys[] = {
    { "A S W Z",LETTER('A'),LETTER('S'),LETTER('W'),LETTER('Z'),K_SPACE,K_ENTER },  // The keys with arrows on them
    { "A D W S",LETTER('A'),LETTER('D'),LETTER('W'),LETTER('S'),K_SPACE,K_ENTER },
    { "A D W X",LETTER('A'),LETTER('D'),LETTER('W'),LETTER('X'),K_SPACE,K_ENTER },
    { "A S P L",LETTER('A'),LETTER('S'),LETTER('P'),LETTER('L'),K_SPACE,K_ENTER },
    { "O P Q A",LETTER('O'),LETTER('P'),LETTER('Q'),LETTER('A'),K_SPACE,K_ENTER },
    { "J L I M",LETTER('J'),LETTER('L'),LETTER('I'),LETTER('M'),K_SPACE,K_ENTER },
    { ", . Q A",K_COMMA,K_DOT,LETTER('Q'),LETTER('A'),K_SPACE,K_ENTER },
    { "Arrows",LETTER('A') | C,LETTER('S') | C,LETTER('W') | C,LETTER('Z') | C,K_SPACE,K_ENTER }
};
#define PAD_CHOICES     ((int)(sizeof(padKeys) / sizeof(padKeys[0])))
static int padChoice = 0;

int KEYPadChoices(void) { return PAD_CHOICES; }
int KEYGetPadKeys(void) { return padChoice; }
void KEYSetPadKeys(int which) { if (which >= 0 && which < PAD_CHOICES) padChoice = which; }
const char *KEYPadName(int which) { return padKeys[which].name; }
void KEYSetPad(uint8_t bits) { pad = bits; }
void KEYHoldPad(uint8_t bits) { held = bits; }

static void _Press(uint8_t key) {
    if (key & C) rows[K_CONTROL & 7] |= 1 << (K_CONTROL >> 3);
    key &= 63;
    rows[key & 7] |= 1 << (key >> 3);
}

static void _Pad(void) {
    static const struct { uint8_t key,bit; } numbers[] = {
        { KEY_KP4,JOY_LEFT },{ KEY_KP6,JOY_RIGHT },{ KEY_KP8,JOY_UP },{ KEY_KP2,JOY_DOWN },{ KEY_KP0,JOY_BUTTON },{ KEY_KPDOT,JOY_BUTTON2 }
    };
    uint8_t bits = held | pad;
    for (unsigned i = 0;i < sizeof(numbers) / sizeof(numbers[0]);i++) if (KBDIsUSBKeyDown(numbers[i].key)) bits |= numbers[i].bit;
    if (bits & JOY_LEFT) _Press(padKeys[padChoice].left);
    if (bits & JOY_RIGHT) _Press(padKeys[padChoice].right);
    if (bits & JOY_UP) _Press(padKeys[padChoice].up);
    if (bits & JOY_DOWN) _Press(padKeys[padChoice].down);
    if (bits & JOY_BUTTON) _Press(padKeys[padChoice].button);
    if (bits & JOY_BUTTON2) _Press(padKeys[padChoice].button2);
}

void KEYUpdate(void) {
    looking = (looks >= LOOKING) ? looking + 1 : 0;looks = 0;
    bool isShift = KBDIsUSBKeyDown(KEY_LEFTSHIFT) || KBDIsUSBKeyDown(KEY_RIGHTSHIFT);
    const bool wasShift = isShift;
    memset(rows,0,sizeof(rows));
    _Pad();
    for (int i = 0;i < 26;i++) if (KBDIsUSBKeyDown(KEY_A + i)) _Press(1 + i);
    for (int i = 0;i < 10;i++) if (KBDIsUSBKeyDown(KEY_1 + i)) _Press(K_0 + (i + 1) % 10);
    for (unsigned i = 0;i < sizeof(keyMap) / sizeof(keyMap[0]);i++) if (KBDIsUSBKeyDown(keyMap[i].key)) {
        if (wasShift && keyMap[i].shifted == SAME) { _Press(keyMap[i].code & ~S);continue; }
        const uint8_t code = wasShift ? keyMap[i].shifted : keyMap[i].code;
        _Press(code & ~S);
        isShift = (code & S) != 0;
    }
    static int quiet = 0;                                                           // BASIC doesn't look while it uses a tape.
    quiet = TPEIsMoving() ? 0 : quiet + 1;
    if (quiet < QUIET && typeFrame > 0 && typeFrame < DOWN_FRAMES) typeFrame = DOWN_FRAMES;    // The ENTER that started it is let go, or the program would see the rest of it.
    const int typed = (quiet < QUIET) ? -1 : _Typed();
    if (typed >= 0) { _Press(typed & ~S);if (typed & S) isShift = true; }
    if (isShift) _Press(K_SHIFT);
}

uint8_t KEYRows(uint8_t strobe) {
    looks++;
    uint8_t down = 0;
    for (int i = 0;i < 8;i++) if (!(strobe & (1 << i))) down |= rows[i];
    return ~down & 0x3F;
}

bool KEYIsSpecial(uint8_t strobe) {
    for (int i = 0;i < 8;i++) if (!(strobe & (1 << i)) && (rows[i] & 0x40)) return true;
    return false;
}
