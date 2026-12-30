// What the files of this folder share, and what each platform has to give them.
#pragma once

#include <map>
#include <mutex>
#include <string>
#include <vector>

#include <windows.h>

// Its own namespace: the game has classes called Font and Palette, too, and the linker would mix them up.
namespace win32 {

// Every handle points to one of these.
struct Object {
    virtual ~Object() {}
};

struct Bitmap : Object {
    int width, height, pitch;
    int bytes;  // per pixel: 1 with a colour table, or 4. A bitmap with 1 bit per pixel also uses 1.
    bool top_down;
    bool owns_bits;
    BYTE *bits;
    DWORD colours[256];  // 0x00RRGGBB

    Bitmap(int width, int height, int bytes, bool top_down);
    ~Bitmap();
    BYTE *row(int y) const { return bits + (top_down ? y : height - 1 - y) * pitch; }
};

struct Font;

struct Colour : Object {  // a pen or a brush
    COLORREF colour;
    bool empty;
    Colour(COLORREF colour, bool empty) : colour(colour), empty(empty) {}
};
struct Pen : Colour {
    using Colour::Colour;
};
struct Brush : Colour {
    using Colour::Colour;
};

struct Region : Object {
    RECT area;
};

struct Palette : Object {
    PALETTEENTRY entries[256];
};

struct Context : Object {
    Bitmap *bitmap = nullptr;
    Font *font = nullptr;
    Pen *pen = nullptr;
    Brush *brush = nullptr;
    Palette *palette = nullptr;
    COLORREF text_colour = 0;
    UINT align = 0;
    bool clipped = false;
    RECT clip = {0, 0, 0, 0};
    POINT position = {0, 0};
};

}  // namespace win32
using namespace win32;

// gdi.cpp
RECT drawing_area(const Context *context);
DWORD pixel_value(const Context *context, COLORREF colour);
void put_pixel(Context *context, const RECT &area, int x, int y, DWORD value);

// font.cpp
Font *default_font();
void draw_text(Context *context, int x, int y, const char *text, int length);

// files.cpp of the platform
std::string host_path(const char *path);      // where the system has the file with this Windows path
std::vector<std::string> list_folder(const char *pattern);  // names, "*" and "?" allowed
bool is_folder(const std::string &path);

// window.cpp
extern Bitmap *screen;
void screen_changed();
void show_screen(bool now);
void show_film(const Bitmap *picture);  // in place of the screen, until it gets NULL; from any thread
bool ask_for_text(const char *title, const char *question, std::string *answer);  // false: cancelled
