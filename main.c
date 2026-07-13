#define SDL_MAIN_USE_CALLBACKS
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include "core/globals.h"
#include "core/instruction_handling.h"

#define WIDTH 64
#define HEIGHT 32
#define SCALE 10
#define WHITE_COLOR 0xffffffff
#define BLACK_COLOR 0xffffffff

static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

void log_screen(){
    for (size_t i = 0; i < 32; i++)
    {
        for (size_t j = 0; j < 64; j++)
        {
            printf("%d", screen[i * 64 + j] == 0xffffffff);
        }
        printf("\n");
    }
}

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    error_text = (char *)malloc(sizeof(char) * 32);
    error_text = "\00";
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

    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;
    }
    else if (event->type == SDL_EVENT_KEY_DOWN && event->key.scancode == SDL_SCANCODE_1)
    {
        /* code */
    }
    
    return SDL_APP_CONTINUE;
}

SDL_AppResult SDL_AppIterate(void *appstate)
{
    SDL_Surface *surface = NULL;
    uint32_t * pixels = NULL;
    int pitch = 0;
    const double now = ((double)SDL_GetTicks()) / 1000.0;  /* convert from milliseconds to seconds. */

    SDL_UpdateTexture(texture, NULL, screen, WIDTH * 4);
    decode_execute(fetch(), 1, 1);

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