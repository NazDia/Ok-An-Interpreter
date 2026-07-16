#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_audio.h>
#include "core/globals.h"
#include "core/instruction_handling.h"

#define WIDTH 64
#define HEIGHT 32
#define SCALE 10
#define WHITE_COLOR 0xffffffff
#define BLACK_COLOR 0xffffffff
#define NANO_SECOND_EXECUTION_DELTA 1428571
#define TIMERS_INTERVAL 16666666

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_AudioStream *stream = NULL;
static uint64_t prev_ticks = 0;
static uint64_t prev_ticks_timers = 0;
static int current_sine_sample = 0;

void populate_key_maps(){
    keys = (uint8_t *)malloc(0x11 * sizeof(uint8_t));
    memset(keys, 0, 0x11 * sizeof(uint8_t));
    keymap = (uint8_t *)malloc(SDL_SCANCODE_COUNT * sizeof(uint8_t));
    memset(keymap, 0x10, SDL_SCANCODE_COUNT * sizeof(uint8_t));
    keymap[SDL_SCANCODE_1] = 0x1; // 1 -> 1
    keymap[SDL_SCANCODE_2] = 0x2; // 2 -> 2
    keymap[SDL_SCANCODE_3] = 0x3; // 3 -> 3
    keymap[SDL_SCANCODE_4] = 0xC; // 4 -> C
    keymap[SDL_SCANCODE_Q] = 0x4; // Q -> 4
    keymap[SDL_SCANCODE_W] = 0x5; // W -> 5
    keymap[SDL_SCANCODE_E] = 0x6; // E -> 6
    keymap[SDL_SCANCODE_R] = 0xD; // R -> D
    keymap[SDL_SCANCODE_A] = 0x7; // A -> 7
    keymap[SDL_SCANCODE_S] = 0x8; // S -> 8
    keymap[SDL_SCANCODE_D] = 0x9; // D -> 9
    keymap[SDL_SCANCODE_F] = 0xE; // F -> E
    keymap[SDL_SCANCODE_Z] = 0xA; // Z -> A
    keymap[SDL_SCANCODE_X] = 0x0; // X -> 0
    keymap[SDL_SCANCODE_C] = 0xB; // C -> B
    keymap[SDL_SCANCODE_V] = 0xF; // V -> F
}

void try_decrease_timers()
{
    uint64_t current_timer_ticks = SDL_GetTicksNS();
    if (current_timer_ticks - prev_ticks_timers > TIMERS_INTERVAL)
    {
        delay_timer = delay_timer == 0 ? delay_timer : delay_timer - 1;
        sound_timer = sound_timer == 0 ? sound_timer : sound_timer - 1;
        prev_ticks_timers = current_timer_ticks;
    }
    
}

static void SDLCALL feed_audio_stream(void * userdata, SDL_AudioStream * astream, int additional_amount, int total_amount)
{
    additional_amount /= sizeof(float);
    while (additional_amount > 0)
    {
        float samples[128];
        const int total = SDL_min(additional_amount, SDL_arraysize(samples));
        int i;

        for (i = 0; i < total; i++)
        {
            const int freq = 440;
            const float phase = current_sine_sample * freq / 48000.0f;
            samples[i] = sound_timer == 0 ? 0 : SDL_sinf(phase * 2 * SDL_PI_F);
            current_sine_sample++;
        }

        current_sine_sample %= 48000;

        SDL_PutAudioStreamData(astream, samples, total * sizeof(float));
        additional_amount -= total;
    }
    
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    SDL_AudioSpec spec;
    error_text = (char *)malloc(sizeof(char) * 32);
    error_text = "\0";
    populate_key_maps();
    SDL_SetAppMetadata("Example Renderer Clear", "1.0", "com.example.renderer-clear");
    initialize();

    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_CreateWindowAndRenderer(
        "CHIP-8",
        WIDTH * SCALE,
        HEIGHT * SCALE,
        0,
        &window,
        &renderer
    );

    if (!window || ! renderer){
        SDL_Log("%s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    FILE* rom = fopen("./ROM.ch8", "rb");
    if (rom == NULL) {
        SDL_Log("Error opening file");
        return SDL_APP_FAILURE;
    }

    uint16_t buffer_size = MEMORY_SIZE - 0x200;
    uint8_t buffer[buffer_size];
    memset(buffer, 0, 0xe00 * sizeof(uint8_t));
    size_t read_bytes = fread((char *)buffer, 1, buffer_size, rom);
    memcpy(memory + 0x200, buffer, read_bytes * sizeof(uint8_t));
    fclose(rom);

    texture =
    SDL_CreateTexture(
        renderer,
        SDL_PIXELFORMAT_RGBA8888,
        SDL_TEXTUREACCESS_STREAMING,
        WIDTH,
        HEIGHT);

    SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);

    if (!texture){
        SDL_Log("%s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    spec.channels = 1;
    spec.format = SDL_AUDIO_F32;
    spec.freq = 48000;

    stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, feed_audio_stream, NULL);

    if (!stream) {
        SDL_Log("%s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_ResumeAudioStreamDevice(stream);

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    else if (event->type == SDL_EVENT_KEY_DOWN && !event->key.repeat)
    {
        keys[keymap[event->key.scancode]] = 1;
    }
    else if (event->type == SDL_EVENT_KEY_UP)
    {
        keys[keymap[event->key.scancode]] = 0;
    }
    
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    SDL_Surface *surface = NULL;
    uint32_t * pixels = NULL;
    int pitch = 0;
    const uint64_t delta = SDL_GetTicksNS() - prev_ticks;  /* convert from milliseconds to seconds. */

    if (waiting_for_key)
    {
        decode_execute(waiting_for_key, 1, 1);
        try_decrease_timers();
        return SDL_APP_CONTINUE;
    }
    
    if (delta <= NANO_SECOND_EXECUTION_DELTA)
    {
        try_decrease_timers();
        return SDL_APP_CONTINUE;
    }
    
    prev_ticks = SDL_GetTicksNS();
    uint16_t instruction = fetch();

    if (error_text[0] != '\0')
    {
        SDL_Log("%s", error_text);
        return SDL_APP_FAILURE;
    }

    decode_execute(instruction, 1, 1);
    try_decrease_timers(); // Want this to be executed always AFTER executing instructions
    SDL_UpdateTexture(texture, NULL, screen, WIDTH * 4);

    if (error_text[0] != '\0')
    {
        SDL_Log("%s", error_text);
        return SDL_APP_FAILURE;
    }

    if (!SDL_RenderClear(renderer)) SDL_Log("%s\n", SDL_GetError());

    if (!SDL_RenderTexture(renderer, texture, NULL, NULL)) SDL_Log("%s\n", SDL_GetError());

    if (!SDL_RenderPresent(renderer)) SDL_Log("%s\n", SDL_GetError());
    display_change = false;
    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    SDL_Log("result: %d", result);
    SDL_DestroyTexture(texture);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    free(error_text);
    free_memory();
}