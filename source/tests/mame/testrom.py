#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#      Name :      testrom.py
#      Purpose :   Makes a ROM that tests the 6803 and the 6847, to be run in MAME and here.
#      Date :      30th December 2026
#      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       compare.py uses it. It has nothing of Tandy's in it.
#
#       Every instruction but WAI is done 64 times, with registers, flags and memory that are random but always the
#       same, and what it did, and how long it took, are added to a sum. There is a sum for each at SUMS, in the order of
#       TESTS. Then the timer is tried, and what was seen is at TIMES. At the end DONE is $A5.
#
#       (The addresses are the MC-10's : RAM at $4000, ROM at $E000.)
#

ROM = 0xE000
DATA,STACK,SUMS,TIMES,DONE = 0x4200,0x4340,0x4400,0x4700,0x47FF
STUB = 0x4100
SEED,COUNT,ENTRY,SUM,OUT,T0 = 0xA0,0xA2,0xA4,0xA6,0xA8,0xAA
RCC,RA,RB,RX,RS,RT,LEFT = 0xB0,0xB1,0xB2,0xB3,0xB5,0xB7,0xB9
OPERAND = 0x90
DIRECT_CODE = 0xC0
LOOPS = 64
RANDOM_X,DATA_X,VALID_S,CODE_X,RETURN_S = range(5)                            # What each needs : see Make()

class Code:
    def __init__(self): self.bytes = bytearray();self.labels = {};self.later = []
    def Here(self): return ROM + len(self.bytes)
    def Label(self,name): self.labels[name] = self.Here()
    def __call__(self,*parts):                                                  # Numbers, or (name,"word") and (name,"near")
        for p in parts:
            if isinstance(p,tuple): self.later.append((len(self.bytes),) + p);self.bytes += b"\0\0" if p[1] == "word" else b"\0"
            else: self.bytes.append(p & 0xFF)
    def Word(self,op,value): self(op,value >> 8,value)
    def Finish(self):
        for at,name,kind in self.later:
            to = self.labels[name]
            if kind == "word": self.bytes[at:at + 2] = to.to_bytes(2,"big")
            else:
                distance = to - (ROM + at + 1)
                assert -128 <= distance < 128,name
                self.bytes[at] = distance & 0xFF

def Tests():                                                                    # (three bytes, what it needs)
    NOP,out = 0x01,[]
    for op in [ 0x01,0x04,0x05 ] + list(range(0x06,0x12)) + [ 0x16,0x17,0x19,0x1B ]: out.append(((op,NOP,NOP),RANDOM_X))
    for op in range(0x20,0x30): out.append(((op,1,0x4C),RANDOM_X))              # Over an INCA, or not
    for op in range(0x30,0x3E):
        if op not in (0x39,0x3B): out.append(((op,NOP,NOP),DATA_X if op == 0x35 else RANDOM_X))
    out += [ ((0x39,NOP,NOP),RETURN_S),((0x3B,NOP,NOP),RANDOM_X),((0x3F,NOP,NOP),RANDOM_X) ]
    for column in range(16):
        if column in (1,2,5,11,14): continue
        for op in (0x40,0x50): out.append(((op + column,NOP,NOP),RANDOM_X))
        out.append(((0x60 + column,0x11,NOP),DATA_X))
        out.append(((0x70 + column,(DATA + 9) >> 8,DATA + 9),RANDOM_X))
    out += [ ((0x6E,3,NOP),CODE_X),((0x7E,STUB >> 8,STUB + 3),RANDOM_X) ]
    for op in range(0x80,0x100):
        column,mode = op & 15,(op >> 4) & 3
        isLDS = op < 0xC0 and column == 14
        if op == 0x8D: out.append(((op,1,NOP),RANDOM_X))
        elif isLDS and mode == 0: out.append(((op,STACK >> 8,STACK - 32),RANDOM_X))
        elif mode == 0:
            if column not in (7,13,15): out.append(((op,0x5A,0xC3 if column in (3,12,14) else NOP),RANDOM_X))
        elif op == 0x9D: out.append(((op,DIRECT_CODE,NOP),RANDOM_X))
        elif op == 0xAD: out.append(((op,3,NOP),CODE_X))
        elif op == 0xBD: out.append(((op,STUB >> 8,STUB + 3),RANDOM_X))
        elif mode == 1: out.append(((op,OPERAND,NOP),VALID_S if isLDS else RANDOM_X))
        elif mode == 2: out.append(((op,0x23,NOP),VALID_S if isLDS else DATA_X))
        else: out.append(((op,(DATA + 0x31) >> 8,DATA + 0x31),VALID_S if isLDS else RANDOM_X))
    return out

TESTS = Tests()

def Times(c):                                                                   # Each writes words at TIMES, by X
    def Log(): c(0xED,0,0x08,0x08)                                              # std 0,x ; inx ; inx
    def Flags(): c(0x96,0x08,0x16);Log()                                        # ldaa tcsr ; tab
    def Compare(after):                                                         # Set it for so many cycles from now, which is in $90
        c(0xDC,0x09,0xC3,after >> 8,after,0xDD,0x90,0x96,0x08,0xDC,0x90,0xDD,0x0B)
    c.Word(0xCE,TIMES)
    for after in (0x0040,0x1234):
        Compare(after)
        c(0x96,0x08,0x85,0x40,0x27,0xFA,0xDC,0x09,0x93,0x90);Log()              # Wait for its flag. How late is it seen ?
        Flags();c(0xDC,0x90,0xDD,0x0B);Flags()                                  # Set until the register is written
    c(0x96,0x08,0x96,0x09,0x97,0x09,0xDC,0x09);Log();Flags()                    # Writing the counter, which soon goes round
    c(0x96,0x09);Flags()                                                        # Reading it clears the flag
    c(0xDF,0x94);Compare(0x0200)                                                # An interrupt, from a loop that counts
    c(0x86,0x08,0x97,0x08);c.Word(0xCE,0);c(0x0E,0x08,0x20,0xFD)
    c.Label("compare");c(0xDC,0x09,0x93,0x90,0xDD,0x96,0x86,0,0x97,0x08,0x30,0xEC,3,0xDD,0x92)
    c.Word(0x8E,STACK);c(0xDE,0x94,0xDC,0x92);Log();c(0xDC,0x96);Log()          # The loop's count, and how late it was
    c(0xDF,0x94,0x96,0x08,0x96,0x09,0x86,0x04,0x97,0x08,0x97,0x09,0x0E,0x3E)    # And the overflow's, with WAI
    c(0xDC,0x98,0xDE,0x94);Log()
    c(0x96,0x14,0x16);Log()                                                     # The RAM's switch

def Handlers(c): c.Label("overflow");c(0xDC,0x09,0xDD,0x98,0x86,0,0x97,0x08,0x3B)

def Make(screen = None,latch = 0):
    """screen : fill that many bytes at $4000 with random ones, with this in the latch, instead of the tests."""
    c = Code()
    def Call(name): c(0xBD,(name,"word"))
    def Random(where): Call("random");c(0xDC,SEED,0xDD,where)
    c.Label("start");c(0x0F);c.Word(0x8E,STACK - 24);c(0x4F,0x97,0x08);c.Word(0xCC,0x1357);c(0xDD,SEED)
    if screen is not None:
        c(0x86,latch);c.Word(0xB7,0xBFFF);c.Word(0x8E,0xFF);c.Word(0xCE,0x4000)
        c.Label("fill");Call("random");c(0xD6,SEED + 1,0xE7,0)
        c(0x3C,0x32,0x33,0x81,0x40,0x26,2,0xE7,0,0x08)                          # (The first 256 are every one there is.)
        c.Word(0x8C,0x4000 + screen);c(0x26,("fill","near"))
        c.Label("stop");c(0x20,("stop","near"))
    c.Word(0xCE,SUMS);c(0xDF,OUT)
    c(0x86,0x7E,0x97,DIRECT_CODE);c.Word(0xB7,STUB + 3);c(0xCC,("after","word"),0xDD,DIRECT_CODE + 1);c.Word(0xFD,STUB + 4)
    c(0xCE,("table","word"),0xDF,ENTRY)
    c.Label("next")                                                             # An instruction, put in the stub
    c(0xDE,ENTRY,0xEC,0);c.Word(0xFD,STUB);c(0xA6,2);c.Word(0xB7,STUB + 2);c(0xA6,3,0x97,LEFT)
    c.Word(0xCC,0);c(0xDD,SUM,0x86,LOOPS,0x97,COUNT)
    c.Label("again")                                                            # Random memory, and registers
    c.Word(0x8E,STACK - 24);c.Word(0xCE,DATA)
    c.Label("memory");Call("random");c(0xDC,SEED,0xED,0,0x08,0x08);c.Word(0x8C,DATA + 0x40);c(0x26,("memory","near"))
    c.Word(0xCE,STACK - 10)
    c.Label("stack");Call("random");c(0xDC,SEED,0xED,0,0x08,0x08);c.Word(0x8C,STACK + 10);c(0x26,("stack","near"))
    Random(OPERAND);Random(RX);Random(RCC);Random(RB)
    c(0x96,RB,0x97,RA,0x96,SEED + 1,0x97,RB,0x96,RCC,0x8A,0xD0,0x97,RCC)        # CC, always with I
    Random(RX)
    c.Word(0xB6,STACK + 1);c(0x8A,0xD0);c.Word(0xB7,STACK + 1)                  # What RTI, and RTS, will pull
    c.Word(0xCC,STUB + 3);c.Word(0xFD,STACK + 6)
    c.Word(0x8E,STACK)
    for needs,x in ((DATA_X,DATA),(VALID_S,DATA),(CODE_X,STUB)):
        c(0xD6,LEFT,0xC1,needs,0x26,5);c.Word(0xCC,x);c(0xDD,RX)
    c(0xD6,LEFT,0xC1,VALID_S,0x26,14);c.Word(0xCC,STACK - 32);c(0xDD,OPERAND);c.Word(0xFD,DATA + 0x23);c.Word(0xFD,DATA + 0x31);c(0x01,0x01,0x01)
    c(0xD6,LEFT,0xC1,RETURN_S,0x26,3);c.Word(0x8E,STACK + 5)
    c(0xDC,0x09,0xDD,T0)
    c(0xDE,RX,0xD6,RB,0x96,RA,0x36,0x96,RCC,0x06,0x32,0x7E,STUB >> 8,STUB)
    c.Label("after")
    c(0x36,0x07,0x97,RCC,0x32,0x97,RA,0xD7,RB,0xDF,RX,0x9F,RS)
    c(0xDC,0x09,0x93,T0,0xDD,RT)
    c.Word(0x8E,STACK - 24)
    for first,end in ((RCC,LEFT),(DATA,DATA + 0x40),(OPERAND,OPERAND + 2),(STACK - 10,STACK + 10)):
        c.Word(0xCE,first);c.Word(0xCC,end);Call("add")
    c.Word(0x7A,COUNT);c(0x27,3,0x7E,("again","word"))
    c(0xDE,OUT,0xDC,SUM,0xED,0,0x08,0x08,0xDF,OUT)
    c(0xDE,ENTRY,0xC6,4,0x3A,0xDF,ENTRY,0x8C,("end","word"),0x27,3,0x7E,("next","word"))
    c.Word(0x8E,STACK)
    Times(c)
    c(0x86,0xA5);c.Word(0xB7,DONE)
    c.Label("done");c(0x20,("done","near"))
    Handlers(c)
    c.Label("random")                                                           # Three steps of a shift register
    c(0x3C,0x37,0x36);c.Word(0xCE,3)
    c.Label("step");c(0xDC,SEED,0x05,0x24,2,0xC8,0x2D,0xDD,SEED,0x09,0x26,("step","near"))
    c(0x32,0x33,0x38,0x39)
    c.Label("add")                                                              # From X to D, into the sum
    c(0xDD,T0)
    c.Label("each");c(0xDC,SUM,0x05,0xC9,0,0xEB,0,0x89,0,0x88,0x15,0xDD,SUM,0x08,0x9C,T0,0x26,("each","near"),0x39)
    c.Label("table")
    for code,needs in TESTS: c(*code,needs)
    c.Label("end")
    c.Finish()
    rom = c.bytes + bytes(0x2000 - 16 - len(c.bytes))
    L = c.labels
    for vector in (L["done"],L["overflow"],L["compare"],L["done"],L["done"],L["after"],L["done"],L["start"]): rom += vector.to_bytes(2,"big")
    assert len(rom) == 0x2000
    return bytes(rom)
