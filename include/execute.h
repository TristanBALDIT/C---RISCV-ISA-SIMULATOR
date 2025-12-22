#ifndef EXEC_H
#define EXEC_H

#include <stdint.h>
#include "decode.h"
#include "instruction.h"
#include "registers.h"
#include "memory.h"
#include "hart.h"

int executeInstruction(decoded_fields decoded, Memory *mem, Hart *hart );
    
int handleRType(decoded_fields instr, Hart *hart);
int handleIType(decoded_fields instr, Memory *memory, Hart *hart);
int handleSType(decoded_fields instr, Memory *memory, Hart *hart);
int handleUType(decoded_fields instr, Hart *hart);
int handleBType(decoded_fields instr, Hart *hart);
int handleJType(decoded_fields instr, Hart *hart);

// I-Type Helpers
int handleIArithmetic(decoded_fields instr, Hart *hart);
int handleILoad(decoded_fields instr, Memory *memory, Hart *hart);
int handleJALR(decoded_fields instr, Hart *hart);
int handleECALL(Memory *memory, Hart *hart);
int handleCSR(decoded_fields instr, Hart *hart);

#endif