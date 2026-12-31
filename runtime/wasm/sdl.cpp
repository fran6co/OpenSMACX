// Functions of SDL that take or return more than numbers and data. The program outside has SDL and all its other
// functions (../native/sdl.cpp).
#include <SDL3/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include <process.h>

#include "host.h"

namespace {
struct Call {
    uint32_t function, data, first, second;
};
}  // namespace

extern "C" {
void HOST(error)(char *text, int size);
bool HOST(display_mode)(SDL_DisplayID display, SDL_DisplayMode *mode);
bool HOST(message_box)(uint32_t flags, const char *title, const char *text, const SDL_MessageBoxButtonData *buttons,
                       int count, int *answer);
bool HOST(poll_event)(SDL_Event *event, char *text, int size);
void HOST(keyboard)(bool *state, int size);
SDL_Cursor *HOST(colour_cursor)(uint32_t format, int width, int height, const void *pixels, int pitch, int x, int y);
SDL_AudioStream *HOST(open_sound)(const SDL_AudioSpec *format, SDL_AudioStreamCallback function, void *data);
bool HOST(next_sound_call)(uint32_t result, Call *call);
SDL_TimerID HOST(add_timer)(uint32_t interval, SDL_TimerCallback function, void *data);
bool HOST(next_timer_call)(uint32_t result, Call *call);

const char *SDL_GetError() {
    static thread_local char text[512];
    host_error(text, sizeof text);
    return text;
}

const SDL_DisplayMode *SDL_GetDesktopDisplayMode(SDL_DisplayID display) {
    static SDL_DisplayMode mode;
    return host_display_mode(display, &mode) ? &mode : NULL;
}

bool SDL_ShowMessageBox(const SDL_MessageBoxData *box, int *answer) {
    return host_message_box(box->flags, box->title, box->message, box->buttons, box->numbuttons, answer);
}

bool SDL_PollEvent(SDL_Event *event) {
    static char text[1024];
    if (!host_poll_event(event, text, sizeof text)) return false;
    if (event->type == SDL_EVENT_TEXT_INPUT) event->text.text = text;
    return true;
}

const bool *SDL_GetKeyboardState(int *count) {
    static bool state[SDL_SCANCODE_COUNT];
    host_keyboard(state, SDL_SCANCODE_COUNT);
    if (count) *count = SDL_SCANCODE_COUNT;
    return state;
}

// Only cursors use surfaces, with four bytes per pixel.
SDL_Surface *SDL_CreateSurface(int width, int height, SDL_PixelFormat format) {
    SDL_Surface *surface = (SDL_Surface *)calloc(1, sizeof *surface);
    surface->format = format;
    surface->w = width;
    surface->h = height;
    surface->pitch = width * 4;
    surface->pixels = calloc(height, surface->pitch);
    return surface;
}

void SDL_DestroySurface(SDL_Surface *surface) {
    free(surface->pixels);
    free(surface);
}

SDL_Cursor *SDL_CreateColorCursor(SDL_Surface *surface, int x, int y) {
    return host_colour_cursor(surface->format, surface->w, surface->h, surface->pixels, surface->pitch, x, y);
}

void *SDL_LoadFile(const char *path, size_t *size) {
    FILE *file = fopen(path, "rb");
    if (file == NULL) return NULL;
    fseek(file, 0, SEEK_END);
    const long length = ftell(file);
    rewind(file);
    char *data = (char *)malloc(length + 1);
    *size = fread(data, 1, length, file);
    data[*size] = 0;
    fclose(file);
    return data;
}

void SDL_free(void *memory) { free(memory); }

SDL_ThreadID SDL_GetCurrentThreadID() { return (uintptr_t)pthread_self(); }

Uint32 SDL_StepUTF8(const char **text, size_t *) {
    const unsigned char *at = (const unsigned char *)*text;
    if (*at == 0) return 0;
    int more = *at >= 0xF0 ? 3 : *at >= 0xE0 ? 2 : *at >= 0xC0 ? 1 : 0;
    Uint32 character = more ? *at & (0x3F >> more) : *at;
    for (++at; more > 0 && (*at & 0xC0) == 0x80; --more) character = character << 6 | (*at++ & 0x3F);
    *text = (const char *)at;
    return character;
}

// SDL calls these functions on its own threads, which cannot come in here. So a thread of the game waits for the calls.
static SDL_AudioStream *sound;

static void run_sound_calls(void *) {
    for (Call call; host_next_sound_call(0, &call);)
        ((SDL_AudioStreamCallback)call.function)((void *)call.data, sound, call.first, call.second);
}

SDL_AudioStream *SDL_OpenAudioDeviceStream(SDL_AudioDeviceID, const SDL_AudioSpec *format,
                                           SDL_AudioStreamCallback function, void *data) {
    sound = host_open_sound(format, function, data);
    if (sound) _beginthread(run_sound_calls, 0, NULL);
    return sound;
}

static void run_timer_calls(void *) {
    uint32_t next = 0;
    for (Call call; host_next_timer_call(next, &call);)
        next = ((SDL_TimerCallback)call.function)((void *)call.data, call.first, call.second);
}

SDL_TimerID SDL_AddTimer(Uint32 interval, SDL_TimerCallback function, void *data) {
    static const unsigned long thread = _beginthread(run_timer_calls, 0, NULL);
    (void)thread;
    return host_add_timer(interval, function, data);
}
}
