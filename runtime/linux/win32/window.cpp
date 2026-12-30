// The window, messages, keyboard, mouse and timers, with SDL3.
#include <SDL3/SDL.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <utility>

#include "win32.h"

#include <commdlg.h>
#include <mmsystem.h>

namespace {
struct Window : Object {
    WNDPROC procedure;
    LONG data[64] = {};  // GetWindowLong, by -index
    RECT area = {0, 0, 0, 0};
    std::vector<std::string> items;  // of a list box
};
}  // namespace

static std::map<std::string, WNDPROC> classes;
static Window *main_window;
static SDL_Window *sdl_window;
static SDL_Renderer *renderer;
static SDL_Texture *texture;
static SDL_ThreadID main_thread;
static bool window_shown;

Bitmap *screen;
static bool screen_dirty;
static Uint64 last_shown;
static RECT invalid = {0, 0, 0, 0};

static std::recursive_mutex queue_lock;
static std::condition_variable_any queue_changed;
static std::deque<MSG> queue;

namespace {
struct Timer {
    UINT_PTR id;
    UINT interval;
    Uint64 due;
    TIMERPROC procedure;
};
}  // namespace
static std::vector<Timer> timers;

static Window *window_of(HWND handle) { return static_cast<Window *>((Object *)handle); }
static HWND handle_of(Window *window) { return (HWND) static_cast<Object *>(window); }

// The screen

static void start_sdl() {
    if (screen) return;
    SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");  // kill ends the program
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        fprintf(stderr, "opensmacx: SDL cannot open the display: %s\n", SDL_GetError());
        exit(1);
    }
    main_thread = SDL_GetCurrentThreadID();
    int width = 0, height = 0;
    // OPENSMACX_WINDOW=1024x768 plays in a window of that size. Without it the game fills the screen.
    const char *size = getenv("OPENSMACX_WINDOW");
    if (size == NULL || sscanf(size, "%dx%d", &width, &height) != 2 || width < 640 || height < 480) {
        size = NULL;
        const SDL_DisplayMode *mode = SDL_GetDesktopDisplayMode(SDL_GetPrimaryDisplay());
        width = mode ? mode->w : 1024;
        height = mode ? mode->h : 768;
    }
    sdl_window = SDL_CreateWindow("Sid Meier's Alpha Centauri", width, height,
                                  SDL_WINDOW_HIDDEN | (size ? SDL_WINDOW_RESIZABLE : SDL_WINDOW_FULLSCREEN));
    renderer = sdl_window ? SDL_CreateRenderer(sdl_window, NULL) : NULL;
    if (renderer == NULL) {
        fprintf(stderr, "opensmacx: SDL cannot open a window: %s\n", SDL_GetError());
        exit(1);
    }
    SDL_SetRenderLogicalPresentation(renderer, width, height, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    screen = new Bitmap(width, height, 4, true);
}

void screen_changed() { screen_dirty = true; }

static std::mutex film_lock;
static std::vector<DWORD> film;
static int film_width, film_height;
static std::atomic<bool> film_runs, film_dirty;

void show_film(const Bitmap *picture) {
    std::lock_guard<std::mutex> guard(film_lock);
    if (picture) {
        film.assign((DWORD *)picture->bits, (DWORD *)picture->bits + picture->width * picture->height);
        film_width = picture->width;
        film_height = picture->height;
    } else {
        screen_dirty = true;
    }
    film_runs = picture != NULL;
    film_dirty = true;
}

static void show_film_picture() {
    static SDL_Texture *film_texture;
    static int width, height;
    std::lock_guard<std::mutex> guard(film_lock);
    if (width != film_width || height != film_height) {
        SDL_DestroyTexture(film_texture);
        width = film_width;
        height = film_height;
        film_texture =
            SDL_CreateTexture(renderer, SDL_PIXELFORMAT_XRGB8888, SDL_TEXTUREACCESS_STREAMING, width, height);
    }
    film_dirty = false;
    SDL_UpdateTexture(film_texture, NULL, film.data(), width * 4);
    const float scale = std::min((float)screen->width / width, (float)screen->height / height);
    const SDL_FRect area = {(screen->width - width * scale) / 2, (screen->height - height * scale) / 2, width * scale,
                            height * scale};
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, film_texture, NULL, &area);
    SDL_RenderPresent(renderer);
}

void show_screen(bool now) {
    if (film_runs) {
        if (film_dirty && window_shown && SDL_GetCurrentThreadID() == main_thread) show_film_picture();
        return;
    }
    if (!screen_dirty || !window_shown || SDL_GetCurrentThreadID() != main_thread) return;
    const Uint64 time = SDL_GetTicks();
    if (!now && time - last_shown < 10) return;  // the next look at the messages shows it
    last_shown = time;
    screen_dirty = false;
    SDL_UpdateTexture(texture, NULL, screen->bits, screen->pitch);
    SDL_RenderClear(renderer);
    SDL_RenderTexture(renderer, texture, NULL, NULL);
    SDL_RenderPresent(renderer);
}

HDC WINAPI GetDC(HWND handle) {
    start_sdl();
    HDC dc = CreateCompatibleDC(NULL);
    static_cast<Context *>((Object *)dc)->bitmap = handle == NULL || window_of(handle) == main_window ? screen : NULL;
    return dc;
}

INT WINAPI ReleaseDC(HWND, HDC dc) {
    DeleteDC(dc);
    show_screen(false);
    return 1;
}

INT WINAPI GetSystemMetrics(INT which) {
    start_sdl();
    switch (which) {
    case SM_CXSCREEN: return screen->width;
    case SM_CYSCREEN: return screen->height;
    case SM_CXCURSOR:
    case SM_CYCURSOR: return 32;
    default: return 0;
    }
}

// Messages

static void post(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    std::lock_guard<std::recursive_mutex> guard(queue_lock);
    MSG entry = {};
    entry.hwnd = window;
    entry.message = message;
    entry.wParam = wparam;
    entry.lParam = lparam;
    entry.time = GetTickCount();
    if (message == WM_MOUSEMOVE && !queue.empty() && queue.back().message == WM_MOUSEMOVE) queue.pop_back();
    queue.push_back(entry);
    queue_changed.notify_all();
}

static WPARAM key_state_flags(SDL_MouseButtonFlags buttons) {
    const SDL_Keymod modifiers = SDL_GetModState();
    return (buttons & SDL_BUTTON_LMASK ? MK_LBUTTON : 0) | (buttons & SDL_BUTTON_RMASK ? MK_RBUTTON : 0)
           | (buttons & SDL_BUTTON_MMASK ? MK_MBUTTON : 0) | (modifiers & SDL_KMOD_SHIFT ? MK_SHIFT : 0)
           | (modifiers & SDL_KMOD_CTRL ? MK_CONTROL : 0);
}

namespace {
struct KeyName {
    SDL_Scancode scancode;
    BYTE key;
    BYTE without_numlock;
};
}  // namespace
static const KeyName keys[] = {
    {SDL_SCANCODE_RETURN, VK_RETURN, 0},     {SDL_SCANCODE_ESCAPE, VK_ESCAPE, 0},
    {SDL_SCANCODE_BACKSPACE, VK_BACK, 0},    {SDL_SCANCODE_TAB, VK_TAB, 0},
    {SDL_SCANCODE_SPACE, VK_SPACE, 0},       {SDL_SCANCODE_CAPSLOCK, VK_CAPITAL, 0},
    {SDL_SCANCODE_PRINTSCREEN, VK_SNAPSHOT, 0}, {SDL_SCANCODE_SCROLLLOCK, VK_SCROLL, 0},
    {SDL_SCANCODE_PAUSE, VK_PAUSE, 0},       {SDL_SCANCODE_INSERT, VK_INSERT, 0},
    {SDL_SCANCODE_HOME, VK_HOME, 0},         {SDL_SCANCODE_PAGEUP, VK_PRIOR, 0},
    {SDL_SCANCODE_DELETE, VK_DELETE, 0},     {SDL_SCANCODE_END, VK_END, 0},
    {SDL_SCANCODE_PAGEDOWN, VK_NEXT, 0},     {SDL_SCANCODE_RIGHT, VK_RIGHT, 0},
    {SDL_SCANCODE_LEFT, VK_LEFT, 0},         {SDL_SCANCODE_DOWN, VK_DOWN, 0},
    {SDL_SCANCODE_UP, VK_UP, 0},             {SDL_SCANCODE_NUMLOCKCLEAR, VK_NUMLOCK, 0},
    {SDL_SCANCODE_KP_DIVIDE, VK_DIVIDE, 0},  {SDL_SCANCODE_KP_MULTIPLY, VK_MULTIPLY, 0},
    {SDL_SCANCODE_KP_MINUS, VK_SUBTRACT, 0}, {SDL_SCANCODE_KP_PLUS, VK_ADD, 0},
    {SDL_SCANCODE_KP_ENTER, VK_RETURN, 0},   {SDL_SCANCODE_KP_1, VK_NUMPAD1, VK_END},
    {SDL_SCANCODE_KP_2, VK_NUMPAD2, VK_DOWN}, {SDL_SCANCODE_KP_3, VK_NUMPAD3, VK_NEXT},
    {SDL_SCANCODE_KP_4, VK_NUMPAD4, VK_LEFT}, {SDL_SCANCODE_KP_5, VK_NUMPAD5, VK_CLEAR},
    {SDL_SCANCODE_KP_6, VK_NUMPAD6, VK_RIGHT}, {SDL_SCANCODE_KP_7, VK_NUMPAD7, VK_HOME},
    {SDL_SCANCODE_KP_8, VK_NUMPAD8, VK_UP},  {SDL_SCANCODE_KP_9, VK_NUMPAD9, VK_PRIOR},
    {SDL_SCANCODE_KP_0, VK_NUMPAD0, VK_INSERT}, {SDL_SCANCODE_KP_PERIOD, VK_DECIMAL, VK_DELETE},
    {SDL_SCANCODE_LCTRL, VK_CONTROL, 0},     {SDL_SCANCODE_RCTRL, VK_CONTROL, 0},
    {SDL_SCANCODE_LSHIFT, VK_SHIFT, 0},      {SDL_SCANCODE_RSHIFT, VK_SHIFT, 0},
    {SDL_SCANCODE_LALT, VK_MENU, 0},         {SDL_SCANCODE_RALT, VK_MENU, 0},
};

static const struct {
    char character;
    BYTE key;
} symbols[] = {{';', VK_OEM_1}, {'=', VK_OEM_PLUS}, {',', VK_OEM_COMMA}, {'-', VK_OEM_MINUS}, {'.', VK_OEM_PERIOD},
               {'/', VK_OEM_2}, {'`', VK_OEM_3},    {'[', VK_OEM_4},     {'\\', VK_OEM_5},    {']', VK_OEM_6},
               {'\'', VK_OEM_7}};

static UINT virtual_key(SDL_Scancode scancode, SDL_Keycode keycode) {
    for (const KeyName &name : keys) {
        if (name.scancode == scancode)
            return name.without_numlock && !(SDL_GetModState() & SDL_KMOD_NUM) ? name.without_numlock : name.key;
    }
    if (scancode >= SDL_SCANCODE_F1 && scancode <= SDL_SCANCODE_F12) return VK_F1 + scancode - SDL_SCANCODE_F1;
    if (keycode >= 'a' && keycode <= 'z') return keycode - 'a' + 'A';
    if (keycode >= '0' && keycode <= '9') return keycode;
    for (const auto &symbol : symbols) {
        if ((SDL_Keycode)symbol.character == keycode) return symbol.key;
    }
    return 0;
}

UINT WINAPI MapVirtualKeyA(UINT code, UINT type) {
    if (type != 2) return 0;
    if ((code >= 'A' && code <= 'Z') || (code >= '0' && code <= '9') || code == VK_SPACE || code == VK_RETURN
        || code == VK_ESCAPE || code == VK_BACK || code == VK_TAB)
        return code;
    if (code >= VK_NUMPAD0 && code <= VK_NUMPAD9) return code - VK_NUMPAD0 + '0';
    switch (code) {
    case VK_MULTIPLY: return '*';
    case VK_ADD: return '+';
    case VK_SUBTRACT: return '-';
    case VK_DECIMAL: return '.';
    case VK_DIVIDE: return '/';
    }
    for (const auto &symbol : symbols) {
        if (symbol.key == code) return symbol.character;
    }
    return 0;
}

static void translate_event(SDL_Event &event) {
    const HWND window = handle_of(main_window);
    SDL_ConvertEventToRenderCoordinates(renderer, &event);
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: {
        const bool down = event.type == SDL_EVENT_KEY_DOWN;
        // The letter without shift, by the user's keyboard layout.
        const SDL_Keycode keycode = SDL_GetKeyFromScancode(event.key.scancode, SDL_KMOD_NONE, false);
        const UINT key = virtual_key(event.key.scancode, keycode);
        if (key == 0) break;
        const LPARAM details = 1 | (down ? 0 : 0xC0000000) | (event.key.repeat ? 0x40000000 : 0);
        const bool alt = (event.key.mod & SDL_KMOD_ALT) && !(event.key.mod & SDL_KMOD_CTRL);
        if (alt || key == VK_MENU) {
            if (down && key == VK_F4) {
                event.type = SDL_EVENT_QUIT;
                translate_event(event);
                break;
            }
            post(window, down ? WM_SYSKEYDOWN : WM_SYSKEYUP, key, details | 0x20000000);
            break;
        }
        post(window, down ? WM_KEYDOWN : WM_KEYUP, key, details);
        if (!down) break;
        // SDL reports only text that can be seen.
        if (key == VK_RETURN || key == VK_ESCAPE || key == VK_BACK || key == VK_TAB)
            post(window, WM_CHAR, key, details);
        else if ((event.key.mod & SDL_KMOD_CTRL) && key >= 'A' && key <= 'Z')
            post(window, WM_CHAR, key - 'A' + 1, details);
        break;
    }
    case SDL_EVENT_TEXT_INPUT: {
        const char *text = event.text.text;
        if (SDL_GetModState() & SDL_KMOD_ALT && !(SDL_GetModState() & SDL_KMOD_MODE)) break;
        while (Uint32 character = SDL_StepUTF8(&text, NULL)) {
            if (character < 0x100) post(window, WM_CHAR, character, 1);
        }
        break;
    }
    case SDL_EVENT_MOUSE_MOTION:
        post(window, WM_MOUSEMOVE, key_state_flags(event.motion.state),
             MAKELPARAM((int)event.motion.x, (int)event.motion.y));
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        const bool down = event.button.down;
        const bool twice = down && event.button.clicks > 1 && event.button.clicks % 2 == 0;
        const WPARAM flags = key_state_flags(SDL_GetMouseState(NULL, NULL));
        const LPARAM place = MAKELPARAM((int)event.button.x, (int)event.button.y);
        if (event.button.button == SDL_BUTTON_LEFT)
            post(window, !down ? WM_LBUTTONUP : twice ? WM_LBUTTONDBLCLK : WM_LBUTTONDOWN, flags, place);
        else if (event.button.button == SDL_BUTTON_RIGHT)
            post(window, !down ? WM_RBUTTONUP : twice ? WM_RBUTTONDBLCLK : WM_RBUTTONDOWN, flags, place);
        break;
    }
    case SDL_EVENT_MOUSE_WHEEL: {
        const int distance = (int)(event.wheel.y * WHEEL_DELTA);
        if (distance != 0)
            post(window, WM_MOUSEWHEEL, MAKEWPARAM(0, distance),
                 MAKELPARAM((int)event.wheel.mouse_x, (int)event.wheel.mouse_y));
        break;
    }
    case SDL_EVENT_WINDOW_FOCUS_GAINED: post(window, WM_ACTIVATE, WA_ACTIVE, 0); break;
    case SDL_EVENT_WINDOW_FOCUS_LOST: post(window, WM_ACTIVATE, WA_INACTIVE, 0); break;
    case SDL_EVENT_WINDOW_EXPOSED:
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: screen_dirty = true; break;
    case SDL_EVENT_QUIT:
        // The game ignores the command to close. Escape leaves the open screen, and on the map it asks whether to quit.
        post(window, WM_KEYDOWN, VK_ESCAPE, 1);
        post(window, WM_CHAR, VK_ESCAPE, 1);
        post(window, WM_KEYUP, VK_ESCAPE, 0xC0000001);
        break;
    }
}

static void look_for_events() {
    if (sdl_window == NULL || SDL_GetCurrentThreadID() != main_thread) return;
    SDL_Event event;
    while (SDL_PollEvent(&event)) translate_event(event);
    show_screen(false);
}

static bool find_message(MSG *message, UINT first, UINT last, bool remove) {
    std::lock_guard<std::recursive_mutex> guard(queue_lock);
    if (first == 0 && last == 0) last = 0xFFFFFFFF;
    for (auto entry = queue.begin(); entry != queue.end(); ++entry) {
        if (entry->message < first || entry->message > last) continue;
        *message = *entry;
        if (remove) queue.erase(entry);
        return true;
    }
    memset(message, 0, sizeof *message);
    message->hwnd = handle_of(main_window);
    message->time = GetTickCount();
    if (window_shown && !IsRectEmpty(&invalid) && first <= WM_PAINT && WM_PAINT <= last) {
        message->message = WM_PAINT;
        return true;
    }
    if (first <= WM_TIMER && WM_TIMER <= last) {
        const Uint64 now = SDL_GetTicks();
        for (Timer &timer : timers) {
            if (timer.due > now) continue;
            message->message = WM_TIMER;
            message->wParam = timer.id;
            message->lParam = (LPARAM)timer.procedure;
            if (remove) timer.due = now + timer.interval;
            return true;
        }
    }
    return false;
}

BOOL WINAPI PeekMessageA(LPMSG message, HWND, UINT first, UINT last, UINT remove) {
    static Uint64 last_look;
    static int idle_looks;
    // The game asks without a pause while it waits. Then let the processor rest.
    if (SDL_GetTicksNS() - last_look > 50000) idle_looks = 0;
    if (idle_looks > 50) SDL_DelayNS(1000000);
    look_for_events();
    MSG found;
    const bool any = find_message(&found, first, last, remove & PM_REMOVE);
    idle_looks = any ? 0 : idle_looks + 1;
    last_look = SDL_GetTicksNS();
    if (any) *message = found;
    return any;
}

BOOL WINAPI GetMessageA(LPMSG message, HWND window, UINT first, UINT last) {
    while (!PeekMessageA(message, window, first, last, PM_REMOVE)) {
        show_screen(true);
        std::unique_lock<std::recursive_mutex> guard(queue_lock);
        queue_changed.wait_for(guard, std::chrono::milliseconds(2));
    }
    return message->message != WM_QUIT;
}

bool ask_for_text(const char *title, const char *question, std::string *answer) {
    const int width = 560, height = 110;
    const int left = (screen->width - width) / 2, top = (screen->height - height) / 2;
    const RECT area = {left, top, left + width, top + height};
    const RECT inside = {left + 1, top + 1, area.right - 1, area.bottom - 1};
    const HDC dc = GetDC(NULL), before = CreateCompatibleDC(NULL);
    Bitmap *covered = new Bitmap(width, height, 4, true);
    SelectObject(before, (HGDIOBJ) static_cast<Object *>(covered));
    BitBlt(before, 0, 0, width, height, dc, left, top, SRCCOPY);
    const HBRUSH frame = CreateSolidBrush(RGB(80, 120, 110)), ground = CreateSolidBrush(RGB(8, 16, 20));
    std::string text = *answer;
    bool done = false, accepted = false;
    bool selected = !text.empty();  // as in the dialogs of the game: the first letter replaces the old answer
    while (!done) {
        FillRect(dc, &area, frame);
        FillRect(dc, &inside, ground);
        const std::string field = selected ? text : text + "_", keys = "Enter: continue     Escape: cancel";
        SetTextColor(dc, RGB(130, 190, 220));
        TextOutA(dc, left + 12, top + 10, title, strlen(title));
        TextOutA(dc, left + 12, top + 34, question, strlen(question));
        TextOutA(dc, left + 12, top + 84, keys.c_str(), keys.size());
        SetTextColor(dc, RGB(255, 255, 255));
        if (selected) {
            SIZE size;
            GetTextExtentPoint32A(dc, field.c_str(), field.size(), &size);
            const RECT mark = {left + 10, top + 57, left + 14 + size.cx, top + 61 + size.cy};
            FillRect(dc, &mark, frame);
        }
        TextOutA(dc, left + 12, top + 59, field.c_str(), field.size());
        screen_changed();
        MSG message;
        GetMessageA(&message, NULL, 0, 0);
        if (message.message == WM_PAINT) ValidateRect(message.hwnd, NULL);
        if (message.message != WM_CHAR) continue;
        if (selected && message.wParam != VK_RETURN && message.wParam != VK_ESCAPE) text.clear();
        selected = false;
        if (message.wParam == VK_RETURN) done = accepted = true;
        else if (message.wParam == VK_ESCAPE) done = true;
        else if (message.wParam == VK_BACK && !text.empty()) text.pop_back();
        else if (message.wParam > ' ' && message.wParam < 0x7F && text.size() < 60) text += (char)message.wParam;
    }
    BitBlt(dc, left, top, width, height, before, 0, 0, SRCCOPY);
    screen_changed();
    DeleteDC(before);
    ReleaseDC(NULL, dc);
    for (Object *object : {(Object *)covered, (Object *)frame, (Object *)ground}) DeleteObject((HGDIOBJ)object);
    if (accepted) *answer = text;
    return accepted;
}

BOOL WINAPI TranslateMessage(const MSG *) { return FALSE; }  // translate_event already added WM_CHAR

LRESULT WINAPI DispatchMessageA(const MSG *message) {
    if (message->message == WM_TIMER && message->lParam) {
        ((TIMERPROC)message->lParam)(message->hwnd, WM_TIMER, message->wParam, message->time);
        return 0;
    }
    return message->hwnd ? SendMessageA(message->hwnd, message->message, message->wParam, message->lParam) : 0;
}

BOOL WINAPI PostMessageA(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (window != HWND_BROADCAST) post(window, message, wparam, lparam);
    return TRUE;
}

BOOL WINAPI PostThreadMessageA(DWORD, UINT message, WPARAM wparam, LPARAM lparam) {
    post(NULL, message, wparam, lparam);
    return TRUE;
}

LRESULT WINAPI CallWindowProcA(WNDPROC procedure, HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    return procedure(window, message, wparam, lparam);
}

LRESULT WINAPI SendMessageA(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    return window ? window_of(window)->procedure(window, message, wparam, lparam) : 0;
}

LRESULT WINAPI DefWindowProcA(HWND window, UINT message, WPARAM, LPARAM) {
    if (message == WM_PAINT) ValidateRect(window, NULL);
    if (message == WM_CLOSE) exit(0);
    return 0;
}

// Windows

static LRESULT WINAPI list_box_procedure(HWND handle, UINT message, WPARAM wparam, LPARAM lparam) {
    const std::vector<std::string> &items = window_of(handle)->items;
    if (message == LB_GETCOUNT) return items.size();
    if (message == LB_GETTEXT && wparam < items.size()) return strlen(strcpy((char *)lparam, items[wparam].c_str()));
    return LB_ERR;
}

static Window *list_box;  // the game has one, hidden, for the names of files

INT WINAPI DlgDirListA(HWND, LPSTR path, INT, INT, UINT types) {
    std::string pattern = path;
    if (is_folder(linux_path(path))) pattern += "\\*";
    list_box->items.clear();
    for (const std::string &name : list_folder(pattern.c_str())) {
        const bool folder = is_folder(name);
        if (name == "." || (folder && !(types & DDL_DIRECTORY)) || (!folder && (types & DDL_EXCLUSIVE))) continue;
        list_box->items.push_back(folder ? "[" + name + "]" : name);
    }
    return TRUE;
}

ATOM WINAPI RegisterClassA(const WNDCLASSA *wanted) {
    classes[wanted->lpszClassName] = wanted->lpfnWndProc;
    return 1;
}
BOOL WINAPI UnregisterClassA(LPCSTR name, HINSTANCE) { return classes.erase(name) != 0; }

HWND WINAPI CreateWindowExA(DWORD, LPCSTR name, LPCSTR title, DWORD style, INT x, INT y, INT width, INT height,
                            HWND, HMENU, HINSTANCE instance, LPVOID) {
    start_sdl();
    Window *window = new Window;
    window->area = {x, y, x + width, y + height};
    window->data[-GWL_STYLE] = style;
    window->data[-GWL_HINSTANCE] = (LONG)instance;
    if (strcmp(name, "LISTBOX") == 0) {
        window->procedure = list_box_procedure;
        list_box = window;
    } else {
        window->procedure = classes[name];
    }
    window->data[-GWL_WNDPROC] = (LONG)window->procedure;
    if (main_window == NULL) {
        main_window = window;
        if (title) SDL_SetWindowTitle(sdl_window, title);
    }
    return handle_of(window);
}

BOOL WINAPI DestroyWindow(HWND handle) {
    Window *window = window_of(handle);
    if (window == main_window) {
        SDL_HideWindow(sdl_window);
        window_shown = false;
        main_window = NULL;
    }
    delete window;
    return TRUE;
}

BOOL WINAPI ShowWindow(HWND handle, INT how) {
    if (window_of(handle) != main_window) return FALSE;
    const bool before = window_shown;
    window_shown = how != SW_HIDE;
    if (window_shown && !before) {
        SDL_ShowWindow(sdl_window);
        SDL_StartTextInput(sdl_window);
        screen_dirty = true;
        InvalidateRect(handle, NULL, TRUE);
    } else if (!window_shown) {
        SDL_HideWindow(sdl_window);
    }
    return before;
}

LONG WINAPI GetWindowLongA(HWND handle, INT which) { return handle ? window_of(handle)->data[-which & 63] : 0; }

LONG WINAPI SetWindowLongA(HWND handle, INT which, LONG value) {
    if (which == GWL_WNDPROC) window_of(handle)->procedure = (WNDPROC)value;
    return std::exchange(window_of(handle)->data[-which & 63], value);
}

BOOL WINAPI GetWindowRect(HWND handle, LPRECT area) {
    *area = window_of(handle)->area;
    return TRUE;
}
BOOL WINAPI MoveWindow(HWND handle, INT x, INT y, INT width, INT height, BOOL) {
    window_of(handle)->area = {x, y, x + width, y + height};
    return TRUE;
}
BOOL WINAPI EnumThreadWindows(DWORD, WNDENUMPROC procedure, LPARAM parameter) {
    return main_window == NULL || procedure(handle_of(main_window), parameter);
}
HWND WINAPI GetParent(HWND) { return NULL; }
HWND WINAPI SetParent(HWND, HWND) { return NULL; }
BOOL WINAPI IsChild(HWND, HWND) { return FALSE; }
BOOL WINAPI IsWindow(HWND handle) { return handle != NULL && window_of(handle) == main_window; }
BOOL WINAPI IsZoomed(HWND) { return FALSE; }
HWND WINAPI GetFocus() {
    return sdl_window && (SDL_GetWindowFlags(sdl_window) & SDL_WINDOW_INPUT_FOCUS) ? handle_of(main_window) : NULL;
}
// The window is the whole screen of the game.
BOOL WINAPI ClientToScreen(HWND, LPPOINT) { return TRUE; }
BOOL WINAPI ScreenToClient(HWND, LPPOINT) { return TRUE; }

// Painting

BOOL WINAPI InvalidateRect(HWND, const RECT *area, BOOL) {
    const RECT all = {0, 0, screen->width, screen->height};
    RECT part;
    if (IntersectRect(&part, area ? area : &all, &all)) UnionRect(&invalid, &invalid, &part);
    return TRUE;
}

BOOL WINAPI ValidateRect(HWND, const RECT *area) {
    RECT common;
    // One rectangle cannot have a hole, so only what covers all of it counts.
    if (area == NULL || (IntersectRect(&common, area, &invalid) && EqualRect(&common, &invalid)))
        invalid = {0, 0, 0, 0};
    return TRUE;
}

HDC WINAPI BeginPaint(HWND handle, LPPAINTSTRUCT paint) {
    memset(paint, 0, sizeof *paint);
    paint->hdc = GetDC(handle);
    paint->rcPaint = invalid;
    invalid = {0, 0, 0, 0};
    return paint->hdc;
}

BOOL WINAPI EndPaint(HWND handle, const PAINTSTRUCT *paint) {
    ReleaseDC(handle, paint->hdc);
    return TRUE;
}

// Keyboard and mouse

SHORT WINAPI GetAsyncKeyState(INT key) {
    if (sdl_window == NULL) start_sdl();
    if (SDL_GetCurrentThreadID() == main_thread) SDL_PumpEvents();
    const SDL_MouseButtonFlags buttons = SDL_GetMouseState(NULL, NULL);
    if (key == VK_LBUTTON) return buttons & SDL_BUTTON_LMASK ? 0x8000 : 0;
    if (key == VK_RBUTTON) return buttons & SDL_BUTTON_RMASK ? 0x8000 : 0;
    if (key == VK_MBUTTON) return buttons & SDL_BUTTON_MMASK ? 0x8000 : 0;
    const bool *state = SDL_GetKeyboardState(NULL);
    for (int scancode = 0; scancode < SDL_SCANCODE_COUNT; ++scancode) {
        if (!state[scancode]) continue;
        const SDL_Keycode keycode = SDL_GetKeyFromScancode((SDL_Scancode)scancode, SDL_KMOD_NONE, false);
        if (virtual_key((SDL_Scancode)scancode, keycode) == (UINT)key) return (SHORT)0x8000;
    }
    return 0;
}

SHORT WINAPI GetKeyState(INT key) {
    const SDL_Keymod modifiers = SDL_GetModState();
    if (key == VK_CAPITAL) return modifiers & SDL_KMOD_CAPS ? 1 : 0;
    if (key == VK_NUMLOCK) return modifiers & SDL_KMOD_NUM ? 1 : 0;
    return GetAsyncKeyState(key);
}

BOOL WINAPI GetCursorPos(POINT *place) {
    float x, y;
    if (SDL_GetCurrentThreadID() == main_thread) SDL_PumpEvents();
    SDL_GetMouseState(&x, &y);
    SDL_RenderCoordinatesFromWindow(renderer, x, y, &x, &y);
    place->x = (LONG)x;
    place->y = (LONG)y;
    return TRUE;
}

BOOL WINAPI SetCursorPos(INT x, INT y) {
    float window_x, window_y;
    SDL_RenderCoordinatesToWindow(renderer, (float)x, (float)y, &window_x, &window_y);
    SDL_WarpMouseInWindow(sdl_window, window_x, window_y);
    return TRUE;
}

BOOL WINAPI ReleaseCapture() { return TRUE; }

namespace {
struct Pointer : Object {
    SDL_Cursor *cursor;
    ~Pointer() { SDL_DestroyCursor(cursor); }
};
}  // namespace

static Pointer *current_pointer;
static int show_count;

static void show_pointer() {
    if (current_pointer) SDL_SetCursor(current_pointer->cursor);
    if (current_pointer && show_count >= 0) SDL_ShowCursor();
    else SDL_HideCursor();
}

HCURSOR WINAPI LoadCursorA(HINSTANCE, LPCSTR name) {
    start_sdl();
    static std::map<LPCSTR, Pointer *> loaded;
    Pointer *&pointer = loaded[name];
    if (pointer == NULL) {
        SDL_SystemCursor shape = SDL_SYSTEM_CURSOR_DEFAULT;
        if (name == IDC_WAIT) shape = SDL_SYSTEM_CURSOR_WAIT;
        else if (name == IDC_CROSS) shape = SDL_SYSTEM_CURSOR_CROSSHAIR;
        else if (name == IDC_SIZENWSE) shape = SDL_SYSTEM_CURSOR_NWSE_RESIZE;
        else if (name == IDC_SIZENESW) shape = SDL_SYSTEM_CURSOR_NESW_RESIZE;
        else if (name == IDC_SIZEWE) shape = SDL_SYSTEM_CURSOR_EW_RESIZE;
        else if (name == IDC_SIZENS) shape = SDL_SYSTEM_CURSOR_NS_RESIZE;
        else if (name == IDC_SIZEALL) shape = SDL_SYSTEM_CURSOR_MOVE;
        pointer = new Pointer;
        pointer->cursor = SDL_CreateSystemCursor(shape);
    }
    return (HCURSOR) static_cast<Object *>(pointer);
}

HICON WINAPI LoadIconA(HINSTANCE, LPCSTR) { return NULL; }

HICON WINAPI CreateIconIndirect(PICONINFO info) {
    const Bitmap *mask = static_cast<Bitmap *>((Object *)info->hbmMask);
    const Bitmap *colour = static_cast<Bitmap *>((Object *)info->hbmColor);
    SDL_Surface *surface = SDL_CreateSurface(colour->width, colour->height, SDL_PIXELFORMAT_ARGB8888);
    for (int y = 0; y < colour->height; ++y) {
        Uint32 *row = (Uint32 *)((BYTE *)surface->pixels + y * surface->pitch);
        for (int x = 0; x < colour->width; ++x)
            row[x] = mask->row(y)[x] ? 0 : 0xFF000000 | ((const DWORD *)colour->row(y))[x];
    }
    Pointer *pointer = new Pointer;
    pointer->cursor = SDL_CreateColorCursor(surface, info->xHotspot, info->yHotspot);
    SDL_DestroySurface(surface);
    return (HICON) static_cast<Object *>(pointer);
}

HCURSOR WINAPI SetCursor(HCURSOR handle) {
    Pointer *pointer = handle ? static_cast<Pointer *>((Object *)handle) : NULL;
    if (pointer == current_pointer) return handle;
    Pointer *before = std::exchange(current_pointer, pointer);
    show_pointer();
    return before ? (HCURSOR) static_cast<Object *>(before) : NULL;
}

BOOL WINAPI DestroyCursor(HCURSOR handle) {
    Pointer *pointer = static_cast<Pointer *>((Object *)handle);
    if (pointer == current_pointer) current_pointer = NULL;
    delete pointer;
    return TRUE;
}

INT WINAPI ShowCursor(BOOL show) {
    show_count += show ? 1 : -1;
    show_pointer();
    return show_count;
}

// Timers

UINT_PTR WINAPI SetTimer(HWND window, UINT_PTR id, UINT interval, TIMERPROC procedure) {
    KillTimer(window, id);
    timers.push_back({id, std::max(interval, 10u), SDL_GetTicks() + interval, procedure});
    return id;
}

BOOL WINAPI KillTimer(HWND, UINT_PTR id) {
    for (auto timer = timers.begin(); timer != timers.end(); ++timer) {
        if (timer->id == id) {
            timers.erase(timer);
            return TRUE;
        }
    }
    return FALSE;
}

namespace {
struct FastTimer {
    SDL_TimerID timer;
    LPTIMECALLBACK procedure;
    DWORD_PTR parameter;
    UINT id;
    bool again;
};
}  // namespace
static std::map<UINT, FastTimer *> fast_timers;
static std::recursive_mutex fast_lock;

static Uint32 SDLCALL fast_tick(void *data, SDL_TimerID, Uint32 interval) {
    std::lock_guard<std::recursive_mutex> guard(fast_lock);
    auto found = fast_timers.find((UINT)(UINT_PTR)data);
    if (found == fast_timers.end()) return 0;
    const FastTimer timer = *found->second;
    timer.procedure(timer.id, 0, timer.parameter, 0, 0);
    if (timer.again) return interval;
    delete found->second;
    fast_timers.erase(timer.id);
    return 0;
}

MMRESULT WINAPI timeSetEvent(UINT delay, UINT, LPTIMECALLBACK procedure, DWORD_PTR parameter, UINT flags) {
    static UINT next = 1;
    std::lock_guard<std::recursive_mutex> guard(fast_lock);
    const UINT id = next++;
    FastTimer *timer = new FastTimer{0, procedure, parameter, id, (flags & TIME_PERIODIC) != 0};
    fast_timers[id] = timer;
    timer->timer = SDL_AddTimer(std::max(delay, 1u), fast_tick, (void *)(UINT_PTR)id);
    return id;
}

MMRESULT WINAPI timeKillEvent(UINT id) {
    std::lock_guard<std::recursive_mutex> guard(fast_lock);
    auto found = fast_timers.find(id);
    if (found == fast_timers.end()) return MMSYSERR_INVALPARAM;
    SDL_RemoveTimer(found->second->timer);
    delete found->second;
    fast_timers.erase(found);
    return 0;
}

DWORD WINAPI timeGetTime() { return SDL_GetTicks(); }
DWORD WINAPI GetTickCount() { return SDL_GetTicks(); }

void WINAPI Sleep(DWORD time) {
    show_screen(true);
    SDL_Delay(time);
}

// Boxes

INT WINAPI MessageBoxA(HWND, LPCSTR text, LPCSTR title, UINT type) {
    static const SDL_MessageBoxButtonData ok = {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, IDOK, "OK"};
    static const SDL_MessageBoxButtonData cancel = {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, IDCANCEL, "Cancel"};
    static const SDL_MessageBoxButtonData yes = {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, IDYES, "Yes"};
    static const SDL_MessageBoxButtonData no = {SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, IDNO, "No"};
    std::vector<SDL_MessageBoxButtonData> buttons;
    switch (type & MB_TYPEMASK) {
    case MB_OKCANCEL: buttons = {ok, cancel}; break;
    case MB_YESNO: buttons = {yes, no}; break;
    default: buttons = {ok}; break;
    }
    fprintf(stderr, "opensmacx: %s: %s\n", title ? title : "", text ? text : "");
    const SDL_MessageBoxData box = {SDL_MESSAGEBOX_WARNING, NULL, title ? title : "", text ? text : "",
                                    (int)buttons.size(), buttons.data(), NULL};
    int answer = 0;
    if (!SDL_ShowMessageBox(&box, &answer) || answer <= 0) answer = buttons[buttons.size() - 1].buttonID;
    return answer;
}

BOOL WINAPI MessageBeep(UINT) { return TRUE; }
BOOL WINAPI GetOpenFileNameA(LPOPENFILENAMEA) { return FALSE; }  // only with WindowsFileBox=1
BOOL WINAPI GetSaveFileNameA(LPOPENFILENAMEA) { return FALSE; }
