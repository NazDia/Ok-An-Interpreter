#ifndef CHIP_8_CORE_MEMORY_H
#define CHIP_8_CORE_MEMORY_H

#include "globals.h"

int get_endian();

uint8_t* initialize_memory(size_t size);

uint16_t* initialize_stack(size_t size);

uint32_t* initialize_screen(size_t size);

uint8_t* initialize_registers(size_t size);


#endif