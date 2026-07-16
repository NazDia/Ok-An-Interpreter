#include "instruction_handling.h"

#define SEG_FAULT_ERROR "Segmentation Fault.\n"
#define UNSUPPORTED_INSTRUCTION "Unsupported Instruction.\n"

static uint8_t* registers;
static uint16_t* stack;
static uint16_t program_counter;
static uint8_t stack_index;
static uint16_t index_reg;
static uint32_t rng_state = 0x12345678;

void initialize(){
    screen = initialize_screen(SCREEN_SIZE);
    memory = initialize_memory(MEMORY_SIZE);
    registers = initialize_registers(AMOUNT_OF_REGISTERS);
    stack = initialize_stack(STACK_LEVELS);
    program_counter = 0x200;
    stack_index = 0;
    index_reg = 0;
}

void free_memory(){
    free(screen);
    free(memory);
    free(registers);
    free(stack);
}

uint16_t fetch(){
    if (program_counter >= MEMORY_SIZE - 1)
    {
        error_text = SEG_FAULT_ERROR;
        return 0;
    }
    
    uint16_t instruction = 
        ((uint16_t)memory[program_counter] << 8) |
        (uint16_t)memory[program_counter + 1];
    program_counter +=2;
    
    return instruction;
}

void decode_execute(uint16_t instruction, int shift_option_v1, int indexer_v1){
    uint8_t first_nibble = (instruction & 0xF000) >> 12;
    uint8_t temp_nibble;
    uint8_t last_byte;
    uint16_t short_result;
    uint16_t temp_short;
    size_t i;
    uint8_t x;
    uint8_t y;
    switch (first_nibble)
    {
    case 0:
        if (instruction == 0x00e0) // clear the screen 00e0
            memset(screen, 0, SCREEN_SIZE);
        else if (instruction == 0x00ee){ // return 00ee
            if (stack_index <= 0) {
                error_text = "Stack Underflow\n\0";
                return;
            }
            program_counter = stack[--stack_index];
        }
        else {
            error_text = UNSUPPORTED_INSTRUCTION;
            return;
        }
        break;

    case 1: // jump
        program_counter = instruction & 0x0FFF;
        program_counter = instruction & 0xFFF;
        break;

    case 2: // call subroutine
        if (stack_index >= STACK_LEVELS) {
            error_text = "Stack Overflow\n\0";
            return;
        }
        stack[stack_index++] = program_counter;
        program_counter = instruction & 0xFFF;
        break;

    case 3: // Eq comp const
        program_counter += (registers[(instruction & 0xf00) >> 8] == (instruction & 0xff)) << 1;
        break;

    case 4: // neq comp const
        program_counter += (registers[(instruction & 0xf00) >> 8] != (instruction & 0xff)) << 1;
        break;

    case 5: // skip equality comp reg
        if (instruction & 0xf != 0) {
            error_text = UNSUPPORTED_INSTRUCTION;
            return;
        }
        program_counter += (registers[(instruction & 0xf00) >> 8] == registers[(instruction & 0xf0) >> 4]) << 1;
        break;

    case 6: // set const
        registers[(instruction & 0xf00) >> 8] = instruction & 0xff;
        break;

    case 7: // add const
        registers[(instruction & 0xf00) >> 8] += instruction & 0xff;
        break;

    case 8: // logic arithmetic
        temp_nibble = instruction & 0xf;
        switch (temp_nibble)
        {
        case 0: // set
            registers[(instruction & 0xf00) >> 8] = registers[(instruction & 0xf0) >> 4];
            break;

        case 1: // or
            registers[(instruction & 0xf00) >> 8] |= registers[(instruction & 0xf0) >> 4];
            break;

        case 2: // and
            registers[(instruction & 0xf00) >> 8] &= registers[(instruction & 0xf0) >> 4];
            break;

        case 3: // xor
            registers[(instruction & 0xf00) >> 8] ^= registers[(instruction & 0xf0) >> 4];
            break;

        case 4: // add
            x = (instruction & 0xf00) >> 8;
            short_result = registers[x];
            temp_short = short_result;
            short_result += registers[(instruction & 0xf0) >> 4];
            registers[x] = short_result;
            registers[0xf] = short_result < temp_short;
            break;

        case 5: // subtract
            x = (instruction & 0xf00) >> 8;
            short_result = registers[x];
            temp_short = short_result;
            short_result -= registers[(instruction & 0xf0) >> 4];
            registers[x] = short_result;
            registers[0xf] = short_result < temp_short;
            break;

        case 6: // shift
            if (shift_option_v1) // old version
            {
                temp_short = registers[(instruction & 0xf0) >> 4];
                registers[0xf] = temp_short & 1;
                registers[(instruction & 0xf00) >> 8] = temp_short >> 1;
            }
            else{ // newer version
                x = (instruction & 0xf00) >> 8;
                temp_short = registers[x];
                registers[0xf] = temp_short & 1;
                registers[x] >>= 1;
            }
            break;

        case 7: // subtract
            x = (instruction & 0xf00) >> 8;
            short_result = registers[(instruction & 0xf0) >> 4];
            temp_short = short_result;
            short_result -= registers[x];
            registers[x] = short_result;
            registers[0xf] = short_result < temp_short;
            break;

        case 0xe: // shift
            if (shift_option_v1)
            {
                temp_short = registers[(instruction & 0xf0) >> 4];
                registers[0xf] = temp_short >> 15;
                registers[(instruction & 0xf00) >> 8] = temp_short << 1;
            }
            else{
                x = (instruction & 0xf00) >> 8;
                temp_short = registers[x];
                registers[0xf] = temp_short >> 15;
                registers[x] = temp_short << 1;
            }
            break;
        
        default:
            error_text = UNSUPPORTED_INSTRUCTION;
            break;
        }
        break;

    case 9: // skip nequality comp reg
        if (instruction & 0xf != 0) {
            error_text = UNSUPPORTED_INSTRUCTION;
            return;
        }
        program_counter += (registers[(instruction & 0xf00) >> 8] != registers[(instruction & 0xf0) >> 4]) << 1;
        break;

    case 0xa: // set index
        index_reg = instruction & 0xfff;
        break;

    case 0xb: // skip offset
        program_counter = ((instruction & 0xfff) + registers[0]) & 0xfff;
        break;

    case 0xc: // random
        uint32_t rng_res = rng_state;
        rng_res ^= rng_res << 13;
        rng_res ^= rng_res >> 17;
        rng_res ^= rng_res << 5;
        rng_state = rng_res;
        registers[(instruction & 0xf00) >> 8] = (uint16_t)(rng_res);
        break;

    case 0xd: // draw call
        display_change = true;
        size_t j;
        x = (uint8_t)registers[(instruction & 0xf00) >> 8] & 0x3f; // x
        y = registers[(instruction & 0xf0) >> 4] & 0x1f; // y
        uint8_t n = instruction & 0xf; // n
        uint16_t carry_flag = 0;
        SDL_Rect rect = {
            .x = x,
            .y = y,
            .w = 8,
            .h = n
        };
        int pitch;
        uint32_t* pixels;
        uint16_t current_index = x + y * 64;
        if (index_reg + n > MEMORY_SIZE){
            error_text = SEG_FAULT_ERROR;
            return;
        }
        if (SDL_LockTexture(texture, &rect, (void **)&pixels, &pitch))
        {
            for (i = 0; i < n; i++, current_index += 56)
            {
                if (y + i < 32)
                {
                    for (j = 0; j < 8; j++, current_index++)
                    {
                        if (x + j < 64){
                            uint8_t on = (screen[current_index] == 0xffffffff);
                            carry_flag |= on & memory[index_reg + i] >> (7 - j);
                            pixels[current_index] = (on ^ (memory[index_reg + i] >> (7 - j) & 1)) ? 0xffffffff : 0x000000ff;
                            screen[current_index] = pixels[current_index];
                        }
                    }
                }
                else {
                    break;
                }
            }
            SDL_UnlockTexture(texture);
        }
        registers[0xf] = carry_flag;
        break;

    case 0xe: // skip if pressed
        last_byte = instruction & 0xff;
        x = registers[(instruction & 0xf00) >> 8];
        if (x < 0x10)
        {
            if (last_byte == 0x9e)
            {
                program_counter += keys[x] * 2;
            }
            else if (last_byte == 0xa1)
            {
                program_counter += (1 - keys[x]) * 2;
            }
            else
            {
                error_text = UNSUPPORTED_INSTRUCTION;
                return;
            }
        }
        break;

    case 0xf:
        last_byte = instruction & 0xff;
        switch (last_byte)
        {
        case 0x07: // set x = delay timer
            registers[(instruction & 0xf00) >> 8] = delay_timer;
            break;

        case 0x0a: // get key
            waiting_for_key = instruction;
            for (i = 0; i < 0x10; i++)
            {
                if (keys[i]){
                    registers[(instruction & 0xf00) >> 8] = i;
                    waiting_for_key = 0;
                    break;
                }
            }
            break;
            
        case 0x15: // set delay timer = x
            delay_timer = registers[(instruction & 0xf00) >> 8] & 0xff;
            break;
            
        case 0x18: // set sound timer = x
            sound_timer = registers[(instruction & 0xf00) >> 8] & 0xff;
            break;
            
        case 0x1e: // add to index
            index_reg += registers[(instruction & 0xf00) >> 8];
            break;

        case 0x29: // font character
            temp_short = registers[(instruction & 0xf00) >> 8] & 0xf;
            index_reg = FONT_START_ADDRESS + FONT_SINGLE_SIZE * temp_short;
            break;

        case 0x33: // transforms to decimal number and stores it in I, I + 1, I + 2 example 0xff = 255 -> 2, 5, 5
            temp_nibble = registers[(instruction & 0xf00) >> 8];
            uint16_t current_index = index_reg;
            uint16_t limit = current_index + 2;
            if (limit >= MEMORY_SIZE){
                error_text = SEG_FAULT_ERROR;
                return;
            }
            memory[current_index] = temp_nibble / 100;
            current_index++;
            memory[current_index] = (temp_nibble / 10) % 10;
            memory[limit] = temp_nibble % 10;
            break;

        case 0x55: // store in memory
            temp_nibble = (instruction & 0xf00) >> 8;
            if (index_reg + temp_nibble * sizeof(uint16_t) >= MEMORY_SIZE - 1){
                error_text = SEG_FAULT_ERROR;
                return;
            }
            temp_nibble++;
            memcpy(memory + index_reg, registers, temp_nibble * sizeof(uint16_t));
            index_reg += indexer_v1 * temp_nibble;
            break;

        case 0x65: // load from memory
            temp_nibble = (instruction & 0xf00) >> 8;
            if (index_reg + temp_nibble * sizeof(uint16_t) >= MEMORY_SIZE - 1){
                error_text = SEG_FAULT_ERROR;
                return;
            }
            temp_nibble++;
            memcpy(registers, memory + index_reg, temp_nibble * sizeof(uint16_t));
            index_reg += indexer_v1 * temp_nibble;
            break;

        default:
            error_text = UNSUPPORTED_INSTRUCTION;
            break;
        }

    default:
        break;
    }
}