#!/usr/bin/env python3
# *******************************************************************************************
# *******************************************************************************************
#
#      Name :      machine.py
#      Purpose :   What belongs to the MC-10 in control.py.
#      Date :      30th December 2026
#      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       control.py is the same in every emulator. The settings, and what they do, are at its start.
#

from control import *

NAME = "the MC-10"
GREETING = "MC10CONTROL"
ROMS = "tandy-mc10"
HAS = "tape rewind turbo sound network profile regs type joy screen"
FRAME_RATE = 14318180 / 16 / (262 * 57)
REGISTERS = [ "A","B","X","S","CC","PC" ]
FLAGS = ("CC","--HINZVC")
JOYSTICK = { "left":1,"right":2,"up":4,"down":8,"fire":16,"b":32 }

def ScreenLines(link):
    d = ReadMemory(link,0x4000,512)
    return [ "".join("#" if c & 0x80 else chr(((c & 0x3F) ^ 0x20) + 0x20) for c in d[y * 32:y * 32 + 32]).rstrip() for y in range(16) ]

@Command("memory [4 | 20]","how much there is, in K. Changing it turns it off and on",words = (0,1))
def MemoryCommand(link,storage,words,args):
    if words and words[0] not in ("4","20"): raise ControlError("memory [4 | 20]")
    print(link.Command("RAM",*[ "{0:X}".format(int(w)) for w in words ]) + "K")

@Command("resetkey","press the reset button","input")
def ResetkeyCommand(link,storage,words,args):
    link.Command("RESETKEY")
