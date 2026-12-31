// The functions of SDL that ../sdl/ calls. They keep their names, except where a pointer or the result needs help from
// ../wasm/sdl.cpp.
#include <SDL3/SDL.h>
#include <stdio.h>

#include <algorithm>
#include <vector>

#include "bridge.h"

using namespace bridge;

// The things of SDL that the game has, by number. 0 is NULL.
static std::vector<void *> things(1);
static std::mutex things_lock;

static int number_of(void *thing) {
    if (thing == nullptr) return 0;
    std::lock_guard<std::mutex> guard(things_lock);
    size_t number = 1;
    while (number < things.size() && things[number] != nullptr) ++number;
    if (number == things.size()) things.push_back(nullptr);
    things[number] = thing;
    return (int)number;
}

template <class T>
struct Thing {
    int number;
    operator T *() const {
        std::lock_guard<std::mutex> guard(things_lock);
        if (number < 0 || (size_t)number >= things.size()) throw OutsideOfMemory();
        return (T *)things[number];
    }
    T *forget() const {
        T *thing = *this;
        std::lock_guard<std::mutex> guard(things_lock);
        if (number != 0) things[number] = nullptr;
        return thing;
    }
};
template <class T>
struct bridge::Slot<Thing<T>> {
    static const wasm_valkind_t KIND = WASM_I32;
    static Thing<T> get(const wasmtime_val_raw_t &slot) { return {slot.i32}; }
};
typedef Thing<SDL_Window> Window;
typedef Thing<SDL_Renderer> Renderer;
typedef Thing<SDL_Texture> Texture;
typedef Thing<SDL_Cursor> Cursor;
typedef Thing<SDL_AudioStream> AudioStream;
typedef In<char> Text;

#define SDL(name, ...) BRIDGE("env", name, __VA_ARGS__)
#define HOST(name, ...) BRIDGE("host", name, __VA_ARGS__)

static void define_window() {
    SDL(SDL_Init, [](uint32_t flags) { return SDL_Init(flags); });
    SDL(SDL_InitSubSystem, [](uint32_t flags) { return SDL_InitSubSystem(flags); });
    SDL(SDL_SetHint, [](Text name, Text value) { return SDL_SetHint(name.get(), value.get()); });
    SDL(SDL_GetPrimaryDisplay, [] { return SDL_GetPrimaryDisplay(); });
    SDL(SDL_CreateWindow, [](Text title, int width, int height, uint64_t flags) {
        return number_of(SDL_CreateWindow(title.get(), width, height, flags));
    });
    SDL(SDL_SetWindowTitle, [](Window window, Text title) { return SDL_SetWindowTitle(window, title.get()); });
    SDL(SDL_ShowWindow, [](Window window) { return SDL_ShowWindow(window); });
    SDL(SDL_HideWindow, [](Window window) { return SDL_HideWindow(window); });
    SDL(SDL_GetWindowFlags, [](Window window) -> uint64_t { return SDL_GetWindowFlags(window); });
    SDL(SDL_StartTextInput, [](Window window) { return SDL_StartTextInput(window); });
    SDL(SDL_CreateRenderer, [](Window window, Text name) { return number_of(SDL_CreateRenderer(window, name.get())); });
    SDL(SDL_SetRenderLogicalPresentation, [](Renderer renderer, int width, int height, int mode) {
        return SDL_SetRenderLogicalPresentation(renderer, width, height, (SDL_RendererLogicalPresentation)mode);
    });
    SDL(SDL_RenderClear, [](Renderer renderer) { return SDL_RenderClear(renderer); });
    SDL(SDL_RenderTexture, [](Renderer renderer, Texture texture, In<SDL_FRect> from, In<SDL_FRect> to) {
        return SDL_RenderTexture(renderer, texture, from.get(), to.get());
    });
    SDL(SDL_RenderPresent, [](Renderer renderer) { return SDL_RenderPresent(renderer); });
    SDL(SDL_CreateTexture, [](Renderer renderer, uint32_t format, int access, int width, int height) {
        return number_of(
            SDL_CreateTexture(renderer, (SDL_PixelFormat)format, (SDL_TextureAccess)access, width, height));
    });
    SDL(SDL_UpdateTexture, [](Texture texture, In<SDL_Rect> area, In<uint8_t> pixels, int pitch) {
        const int rows = area.place ? area->h : ((SDL_Texture *)texture)->h;
        return SDL_UpdateTexture(texture, area.get(), pixels.get((size_t)pitch * rows), pitch);
    });
    SDL(SDL_DestroyTexture, [](Texture texture) { SDL_DestroyTexture(texture.forget()); });
    HOST(error, [](Text text, int size) { SDL_strlcpy(text.get(size), SDL_GetError(), size); });
    HOST(display_mode, [](uint32_t display, In<uint8_t> result) {
        const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(display);
        const size_t size = offsetof(SDL_DisplayMode, internal);
        if (mode != nullptr) memcpy(result.get(size), mode, size);
        return mode != nullptr;
    });
    HOST(message_box, [](uint32_t flags, Text title, Text text, In<uint32_t> buttons, int count, In<int> answer) {
        std::vector<SDL_MessageBoxButtonData> all;
        for (const uint32_t *each = buttons.get((size_t)count * 3); (int)all.size() < count; each += 3)
            all.push_back({each[0], (int)each[1], Text{each[2]}.get()});
        const SDL_MessageBoxData box = {flags, nullptr, title.get(), text.get(), count, all.data(), nullptr};
        return SDL_ShowMessageBox(&box, answer.get());
    });
}

static void define_input() {
    SDL(SDL_PumpEvents, [] { SDL_PumpEvents(); });
    // The numbers of an event are in the same places inside. The text of one comes separately.
    HOST(poll_event, [](In<SDL_Event> result, Text text, int size) {
        SDL_Event event;
        if (!SDL_PollEvent(&event)) return false;
        memcpy(result.get(), &event, sizeof event);
        if (event.type == SDL_EVENT_TEXT_INPUT) SDL_strlcpy(text.get(size), event.text.text, size);
        return true;
    });
    SDL(SDL_ConvertEventToRenderCoordinates, [](Renderer renderer, In<SDL_Event> event) {
        return SDL_ConvertEventToRenderCoordinates(renderer, event.get());
    });
    SDL(SDL_RenderCoordinatesFromWindow, [](Renderer renderer, float x, float y, In<float> to_x, In<float> to_y) {
        return SDL_RenderCoordinatesFromWindow(renderer, x, y, to_x.get(), to_y.get());
    });
    SDL(SDL_RenderCoordinatesToWindow, [](Renderer renderer, float x, float y, In<float> to_x, In<float> to_y) {
        return SDL_RenderCoordinatesToWindow(renderer, x, y, to_x.get(), to_y.get());
    });
    HOST(keyboard, [](In<bool> result, int size) {
        int count;
        const bool *state = SDL_GetKeyboardState(&count);
        memcpy(result.get(size), state, std::min(size, count));
    });
    SDL(SDL_GetModState, [] { return (uint32_t)SDL_GetModState(); });
    SDL(SDL_GetKeyFromScancode, [](uint32_t scancode, uint32_t modifiers, bool for_event) {
        return SDL_GetKeyFromScancode((SDL_Scancode)scancode, (SDL_Keymod)modifiers, for_event);
    });
    SDL(SDL_GetMouseState, [](In<float> x, In<float> y) { return SDL_GetMouseState(x.get(), y.get()); });
    SDL(SDL_WarpMouseInWindow, [](Window window, float x, float y) { SDL_WarpMouseInWindow(window, x, y); });
    SDL(SDL_ShowCursor, [] { return SDL_ShowCursor(); });
    SDL(SDL_HideCursor, [] { return SDL_HideCursor(); });
    SDL(SDL_SetCursor, [](Cursor cursor) { return SDL_SetCursor(cursor); });
    SDL(SDL_CreateSystemCursor, [](int cursor) { return number_of(SDL_CreateSystemCursor((SDL_SystemCursor)cursor)); });
    SDL(SDL_DestroyCursor, [](Cursor cursor) { SDL_DestroyCursor(cursor.forget()); });
    HOST(colour_cursor, [](uint32_t format, int width, int height, In<uint8_t> pixels, int pitch, int x, int y) {
        SDL_Surface *surface = SDL_CreateSurfaceFrom(width, height, (SDL_PixelFormat)format,
                                                     pixels.get((size_t)pitch * height), pitch);
        const int cursor = number_of(SDL_CreateColorCursor(surface, x, y));
        SDL_DestroySurface(surface);
        return cursor;
    });
}

// SDL calls these on threads of its own.
static Calls sound_calls, timer_calls;

// Meanwhile SDL has the stream locked for its own thread. So the game's thread leaves the sound here.
static std::vector<uint8_t> sound;

static void SDLCALL fill_sound(void *call, SDL_AudioStream *to, int wanted, int total) {
    const Call *stream = (const Call *)call;
    sound.clear();
    sound_calls.ask({stream->function, stream->data, (uint32_t)wanted, (uint32_t)total});
    SDL_PutAudioStreamData(to, sound.data(), (int)sound.size());
}

static Uint32 SDLCALL run_timer(void *call, SDL_TimerID timer, Uint32 interval) {
    const Call tick = *(const Call *)call;
    const Uint32 next = timer_calls.ask({tick.function, tick.data, timer, interval});
    if (next == 0) delete (const Call *)call;
    return next;
}

static void define_sound_and_time() {
    HOST(open_sound, [](In<SDL_AudioSpec> format, uint32_t function, uint32_t data) {
        static Call stream;  // the game has one
        stream = {function, data, 0, 0};
        return number_of(
            SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, format.get(), fill_sound, &stream));
    });
    HOST(next_sound_call, [](uint32_t result, In<Call> call) { return sound_calls.next(result, call.get()); });
    SDL(SDL_ResumeAudioStreamDevice, [](AudioStream stream) { return SDL_ResumeAudioStreamDevice(stream); });
    SDL(SDL_PutAudioStreamData, [](AudioStream, In<uint8_t> data, int size) {
        sound.insert(sound.end(), data.get(size), data.get(size) + size);
        return true;
    });
    SDL(SDL_DestroyAudioStream, [](AudioStream stream) {
        SDL_DestroyAudioStream(stream.forget());  // waits for a call that is running
        sound_calls.end();
    });
    HOST(add_timer, [](uint32_t interval, uint32_t function, uint32_t data) {
        return SDL_AddTimer(interval, run_timer, new Call{function, data, 0, 0});
    });
    HOST(next_timer_call, [](uint32_t result, In<Call> call) { return timer_calls.next(result, call.get()); });
    SDL(SDL_RemoveTimer, [](uint32_t timer) { return SDL_RemoveTimer(timer); });
    SDL(SDL_GetTicks, []() -> uint64_t { return SDL_GetTicks(); });
    SDL(SDL_GetTicksNS, []() -> uint64_t { return SDL_GetTicksNS(); });
    SDL(SDL_Delay, [](uint32_t time) { SDL_Delay(time); });
    SDL(SDL_DelayNS, [](uint64_t time) { SDL_DelayNS(time); });
}

void bridge::define_sdl() {
    define_window();
    define_input();
    define_sound_and_time();
}
