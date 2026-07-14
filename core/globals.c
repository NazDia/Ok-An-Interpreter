#include "globals.h"


uint8_t* memory = NULL;
uint32_t* screen = NULL;
uint8_t delay_timer = 0;
uint8_t sound_timer = 0;
bool display_change = false;
char* error_text = "\0";
bool endian = true; // 1 for little-endian, 0 for big-endian
SDL_Texture* texture = NULL;
uint8_t* keys;
uint8_t* keymap;
uint16_t waiting_for_key = 0;