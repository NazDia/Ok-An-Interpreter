#ifndef CHIP_8_CORE_INSTRUCTION_HANDLING_H
#define CHIP_8_CORE_INSTRUCTION_HANDLING_H

#include "globals.h"
#include "memory.h"

void initialize();

void free_memory();

uint16_t fetch();
void decode_execute(uint16_t instruction, int shift_option_v1, int indexer_v1);

#endif