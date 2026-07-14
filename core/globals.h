#ifndef CHIP_8_GLOBALS_H
#define CHIP_8_GLOBALS_H

#include <SDL3/SDL.h>
#include <string.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>

#define MEMORY_SIZE 4096
#define STACK_LEVELS 16
#define SCREEN_SIZE 2048
#define AMOUNT_OF_REGISTERS 16
#define FONT_START_ADDRESS 0x50
#define FONT_SINGLE_SIZE 5


extern uint8_t* memory;
extern uint32_t* screen;
extern uint8_t delay_timer;
extern uint8_t sound_timer;
extern bool display_change;
extern char* error_text;
extern bool endian; // 1 for little-endian, 0 for big-endian
extern SDL_Texture* texture;
extern uint8_t* keys;
extern uint8_t* keymap;
extern uint16_t waiting_for_key;

#endif