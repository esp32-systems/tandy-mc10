// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_disassembler.c
//      Purpose :   6803 disassembler
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#include <stdio.h>
#include <string.h>
#include "cpu_disassembler.h"

//
//      Four characters for each of $00-$3F, then for each operation of the rest.
//
static const char low[] =
    "    nop         lsrdasldtap tpa inx dex clv sev clc sec cli sei "
    "sba cba                 tab tba     daa     aba                 "
    "bra brn bhi bls bcc bcs bne beq bvc bvs bpl bmi bge blt bgt ble "
    "tsx ins pulapulbdes txs pshapshbpulxrts abx rti pshxmul wai swi ";
static const char change[] = "neg         com lsr     ror asr asl rol dec     inc tst jmp clr ";
static const char high[2][65] = {
    "sub cmp sbc subdand bit lda sta eor adc ora add cpx jsr lds sts ",
    "sub cmp sbc adddand bit lda sta eor adc ora add ldd std ldx stx "
};

static int _Undefined(char *buffer,uint8_t op) { sprintf(buffer,"db $%02x",op);return 1; }

static void _Name(char *buffer,const char *table,int n) {
    memcpy(buffer,table + n * 4,4);buffer[4] = '\0';
    for (int i = 3;i >= 0 && buffer[i] == ' ';i--) buffer[i] = '\0';
}

int CPUDisassemble(uint16_t address,char *buffer,CPUPEEKFUNCTION reader) {
    const uint8_t op = (*reader)(address),next = (*reader)(address + 1);
    const int word = (next << 8) | (*reader)(address + 2),column = op & 15,mode = (op >> 4) & 3;
    char name[8];
    if (op < 0x40) {
        _Name(name,low,op);
        if (name[0] == '\0') return _Undefined(buffer,op);
        if ((op & 0xF0) != 0x20) { strcpy(buffer,name);return 1; }
        sprintf(buffer,"%s $%04x",name,(uint16_t)(address + 2 + (int8_t)next));
        return 2;
    }
    if (op < 0x80) {
        _Name(name,change,column);
        if (name[0] == '\0' || (op < 0x60 && column == 14)) return _Undefined(buffer,op);
        if (op < 0x60) { sprintf(buffer,"%s%c",name,(op < 0x50) ? 'a' : 'b');return 1; }
        if (op < 0x70) { sprintf(buffer,"%s $%02x,x",name,next);return 2; }
        sprintf(buffer,"%s $%04x",name,word);
        return 3;
    }
    const bool isB = op >= 0xC0;
    if (op == 0x8D) { sprintf(buffer,"bsr $%04x",(uint16_t)(address + 2 + (int8_t)next));return 2; }
    if (mode == 0 && (column == 7 || column == 13 || column == 15)) return _Undefined(buffer,op);
    _Name(name,high[isB],column);
    if (column < 12 && column != 3) strcat(name,isB ? "b" : "a");
    if (mode == 0) {
        const bool isWide = column == 3 || column == 12 || column == 14;
        if (isWide) sprintf(buffer,"%s #$%04x",name,word); else sprintf(buffer,"%s #$%02x",name,next);
        return isWide ? 3 : 2;
    }
    if (mode == 3) { sprintf(buffer,"%s $%04x",name,word);return 3; }
    sprintf(buffer,(mode == 1) ? "%s $%02x" : "%s $%02x,x",name,next);
    return 2;
}
