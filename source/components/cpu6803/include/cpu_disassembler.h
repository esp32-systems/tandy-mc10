// *******************************************************************************************
// *******************************************************************************************
//
//      Name :      cpu_disassembler.h
//      Purpose :   6803 disassembler
//      Date :      30th December 2026
//      Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
//
// *******************************************************************************************
// *******************************************************************************************

#pragma once

#include <stdint.h>
#include <stdbool.h>

typedef uint8_t (*CPUPEEKFUNCTION)(uint16_t address);                               // Reads a byte, and changes nothing

int CPUDisassemble(uint16_t address,char *buffer,CPUPEEKFUNCTION reader);           // One instruction, in lower case. Returns its length.
