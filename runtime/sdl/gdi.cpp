// Bitmaps, palettes and drawing.
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <utility>

#include "win32.h"

Bitmap::Bitmap(int width, int height, int bytes, bool top_down)
    : width(width), height(height), pitch((width * bytes + 3) & ~3), bytes(bytes), top_down(top_down), owns_bits(true),
      bits((BYTE *)calloc(std::max(1, pitch * height), 1)) {
    memset(colours, 0, sizeof colours);
}

Bitmap::~Bitmap() {
    if (owns_bits) free(bits);
}

static Context *context_of(HDC handle) { return static_cast<Context *>((Object *)handle); }

RECT drawing_area(const Context *context) {
    RECT area = {0, 0, 0, 0};
    if (context->bitmap == NULL) return area;
    area.right = context->bitmap->width;
    area.bottom = context->bitmap->height;
    if (context->clipped) IntersectRect(&area, &area, &context->clip);
    return area;
}

static DWORD rgb_of(COLORREF colour) { return GetRValue(colour) << 16 | GetGValue(colour) << 8 | GetBValue(colour); }

static BYTE nearest(const DWORD *colours, DWORD wanted) {
    int best = 0;
    int distance = INT_MAX;
    for (int i = 0; i < 256; ++i) {
        const int red = (int)(colours[i] >> 16 & 255) - (int)(wanted >> 16 & 255);
        const int green = (int)(colours[i] >> 8 & 255) - (int)(wanted >> 8 & 255);
        const int blue = (int)(colours[i] & 255) - (int)(wanted & 255);
        const int found = red * red + green * green + blue * blue;
        if (found < distance) {
            distance = found;
            best = i;
        }
    }
    return best;
}

DWORD pixel_value(const Context *context, COLORREF colour) {
    const bool index = colour >> 16 == 0x10FF;           // DIBINDEX
    const bool palette_index = colour >> 24 == 1;        // PALETTEINDEX
    if (context->bitmap->bytes == 1)
        return index || palette_index ? colour & 255 : nearest(context->bitmap->colours, rgb_of(colour));
    if ((index || palette_index) && context->palette) {
        const PALETTEENTRY &entry = context->palette->entries[colour & 255];
        return entry.peRed << 16 | entry.peGreen << 8 | entry.peBlue;
    }
    return rgb_of(colour);
}

void put_pixel(Context *context, const RECT &area, int x, int y, DWORD value) {
    if (x < area.left || x >= area.right || y < area.top || y >= area.bottom) return;
    BYTE *row = context->bitmap->row(y);
    if (context->bitmap->bytes == 1) row[x] = (BYTE)value;
    else ((DWORD *)row)[x] = value;
    if (context->bitmap == screen) screen_changed();
}

HGDIOBJ WINAPI GetStockObject(INT which) {
    static Pen black_pen(0, false), white_pen(0xFFFFFF, false), no_pen(0, true);
    static Brush white(0xFFFFFF, false), light(0xC0C0C0, false), grey(0x808080, false), dark(0x404040, false),
        black(0, false), none(0, true);
    Object *object;
    switch (which) {
    case WHITE_BRUSH: object = &white; break;
    case LTGRAY_BRUSH: object = &light; break;
    case GRAY_BRUSH: object = &grey; break;
    case DKGRAY_BRUSH: object = &dark; break;
    case BLACK_BRUSH: object = &black; break;
    case NULL_BRUSH: object = &none; break;
    case WHITE_PEN: object = &white_pen; break;
    case BLACK_PEN: object = &black_pen; break;
    case NULL_PEN: object = &no_pen; break;
    default: object = (Object *)default_font(); break;
    }
    return object;
}

BOOL WINAPI DeleteObject(HGDIOBJ handle) {
    delete (Object *)handle;
    return TRUE;
}

HDC WINAPI CreateCompatibleDC(HDC) {
    Context *context = new Context;
    context->font = default_font();
    context->pen = static_cast<Pen *>((Object *)GetStockObject(BLACK_PEN));
    context->brush = static_cast<Brush *>((Object *)GetStockObject(WHITE_BRUSH));
    return (HDC) static_cast<Object *>(context);
}

HDC WINAPI CreateDCA(LPCSTR, LPCSTR, LPCSTR, const DEVMODEA *) { return CreateCompatibleDC(NULL); }
BOOL WINAPI DeleteDC(HDC handle) { return DeleteObject(handle); }

HGDIOBJ WINAPI SelectObject(HDC dc, HGDIOBJ handle) {
    Context *context = context_of(dc);
    Object *object = (Object *)handle;
    Object *before = NULL;
    if (Bitmap *bitmap = dynamic_cast<Bitmap *>(object)) {
        static Bitmap empty(1, 1, 1, true);  // what a new context holds
        before = context->bitmap ? context->bitmap : &empty;
        context->bitmap = bitmap == &empty ? NULL : bitmap;
    } else if (Pen *pen = dynamic_cast<Pen *>(object)) {
        before = context->pen;
        context->pen = pen;
    } else if (Brush *brush = dynamic_cast<Brush *>(object)) {
        before = context->brush;
        context->brush = brush;
    } else if (object) {
        before = (Object *)context->font;
        context->font = (Font *)object;
    }
    return before;
}

HBITMAP WINAPI CreateDIBSection(HDC, const BITMAPINFO *info, UINT, void **bits, HANDLE, DWORD) {
    const BITMAPINFOHEADER &header = info->bmiHeader;
    Bitmap *bitmap =
        new Bitmap(header.biWidth, abs(header.biHeight), header.biBitCount <= 8 ? 1 : 4, header.biHeight < 0);
    if (bitmap->bits == NULL) {
        delete bitmap;
        return NULL;
    }
    const int colours = header.biBitCount <= 8 ? 1 << header.biBitCount : 0;
    for (int i = 0; i < colours; ++i) {
        const RGBQUAD &colour = info->bmiColors[i];
        bitmap->colours[i] = colour.rgbRed << 16 | colour.rgbGreen << 8 | colour.rgbBlue;
    }
    if (bits) *bits = bitmap->bits;
    return (HBITMAP) static_cast<Object *>(bitmap);
}

UINT WINAPI SetDIBColorTable(HDC dc, UINT first, UINT count, const RGBQUAD *colours) {
    Bitmap *bitmap = context_of(dc)->bitmap;
    if (bitmap == NULL || bitmap->bytes != 1) return 0;
    for (UINT i = 0; i < count && first + i < 256; ++i)
        bitmap->colours[first + i] = colours[i].rgbRed << 16 | colours[i].rgbGreen << 8 | colours[i].rgbBlue;
    return count;
}

INT WINAPI SetDIBits(HDC, HBITMAP handle, UINT first, UINT rows, LPCVOID bits, const BITMAPINFO *info, UINT) {
    // Only for the mask of a cursor: from 256 colours to black and white.
    Bitmap *bitmap = static_cast<Bitmap *>((Object *)handle);
    const int width = info->bmiHeader.biWidth;
    const int height = abs(info->bmiHeader.biHeight);
    const int pitch = (width + 3) & ~3;
    for (int y = first; y < (int)(first + rows) && y < bitmap->height && y < height; ++y) {
        const BYTE *source = (const BYTE *)bits + (info->bmiHeader.biHeight < 0 ? y : height - 1 - y) * pitch;
        for (int x = 0; x < width && x < bitmap->width; ++x) {
            const RGBQUAD &colour = info->bmiColors[source[x]];
            bitmap->row(y)[x] = colour.rgbRed + colour.rgbGreen + colour.rgbBlue > 3 * 127;
        }
    }
    return rows;
}

BOOL WINAPI StretchBlt(HDC to, INT x, INT y, INT width, INT height, HDC from, INT source_x, INT source_y,
                       INT source_width, INT source_height, DWORD) {
    Context *context = context_of(to);
    Bitmap *target = context->bitmap;
    Bitmap *source = context_of(from)->bitmap;
    if (target == NULL || source == NULL) return FALSE;
    if (width <= 0 || height <= 0 || source_width <= 0 || source_height <= 0) return FALSE;
    const RECT area = drawing_area(context);
    const int left = std::max<int>(x, area.left), right = std::min<int>(x + width, area.right);
    const int top = std::max<int>(y, area.top), bottom = std::min<int>(y + height, area.bottom);

    BYTE index[256];
    const bool indexed = target->bytes == 1 && source->bytes == 1;
    if (indexed) {
        const bool same = memcmp(target->colours, source->colours, sizeof target->colours) == 0;
        for (int i = 0; i < 256; ++i) index[i] = same ? i : nearest(target->colours, source->colours[i]);
    }
    for (int row = top; row < bottom; ++row) {
        const int source_row = source_y + (int)((long long)(row - y) * source_height / height);
        if (source_row < 0 || source_row >= source->height) continue;
        const BYTE *input = source->row(source_row);
        BYTE *output = target->row(row);
        for (int column = left; column < right; ++column) {
            const int source_column =
                source_x + (width == source_width ? column - x : (int)((long long)(column - x) * source_width / width));
            if (source_column < 0 || source_column >= source->width) continue;
            if (indexed) {
                output[column] = index[input[source_column]];
            } else {
                const DWORD colour =
                    source->bytes == 1 ? source->colours[input[source_column]] : ((const DWORD *)input)[source_column];
                if (target->bytes == 4) ((DWORD *)output)[column] = colour;
                else output[column] = nearest(target->colours, colour);
            }
        }
    }
    if (target == screen) screen_changed();
    return TRUE;
}

BOOL WINAPI BitBlt(HDC to, INT x, INT y, INT width, INT height, HDC from, INT source_x, INT source_y, DWORD operation) {
    return StretchBlt(to, x, y, width, height, from, source_x, source_y, width, height, operation);
}

INT WINAPI SetStretchBltMode(HDC, INT) { return COLORONCOLOR; }
BOOL WINAPI GdiFlush() { return TRUE; }

// Text

COLORREF WINAPI SetTextColor(HDC dc, COLORREF colour) { return std::exchange(context_of(dc)->text_colour, colour); }
UINT WINAPI SetTextAlign(HDC dc, UINT align) { return std::exchange(context_of(dc)->align, align); }
INT WINAPI SetBkMode(HDC, INT) { return TRANSPARENT; }  // the game never uses OPAQUE

BOOL WINAPI TextOutA(HDC dc, INT x, INT y, LPCSTR text, INT length) {
    if (context_of(dc)->bitmap) draw_text(context_of(dc), x, y, text, length);
    return TRUE;
}

// Shapes

HPEN WINAPI CreatePenIndirect(const LOGPEN *pen) {
    return (HPEN) static_cast<Object *>(new Pen(pen->lopnColor, pen->lopnStyle == PS_NULL));
}
HBRUSH WINAPI CreateSolidBrush(COLORREF colour) { return (HBRUSH) static_cast<Object *>(new Brush(colour, false)); }

BOOL WINAPI MoveToEx(HDC dc, INT x, INT y, LPPOINT before) {
    if (before) *before = context_of(dc)->position;
    context_of(dc)->position = {x, y};
    return TRUE;
}

BOOL WINAPI LineTo(HDC dc, INT to_x, INT to_y) {
    Context *context = context_of(dc);
    int x = context->position.x, y = context->position.y;
    context->position = {to_x, to_y};
    if (context->bitmap == NULL || context->pen->empty) return TRUE;
    const RECT area = drawing_area(context);
    const DWORD value = pixel_value(context, context->pen->colour);
    const int width = abs(to_x - x), height = -abs(to_y - y);
    int error = width + height;
    while (x != to_x || y != to_y) {  // without the last point, as Windows does
        put_pixel(context, area, x, y, value);
        const int twice = 2 * error;
        if (twice >= height) error += height, x += x < to_x ? 1 : -1;
        if (twice <= width) error += width, y += y < to_y ? 1 : -1;
    }
    return TRUE;
}

INT WINAPI FillRect(HDC dc, const RECT *rect, HBRUSH brush) {
    Context *context = context_of(dc);
    if (context->bitmap == NULL) return FALSE;
    const RECT area = drawing_area(context);
    const DWORD value = pixel_value(context, static_cast<Brush *>((Object *)brush)->colour);
    for (int y = std::max(rect->top, area.top); y < std::min(rect->bottom, area.bottom); ++y)
        for (int x = std::max(rect->left, area.left); x < std::min(rect->right, area.right); ++x)
            put_pixel(context, area, x, y, value);
    return TRUE;
}

template <class Inside>
static void draw_shape(HDC dc, const RECT &bounds, Inside inside) {
    Context *context = context_of(dc);
    if (context->bitmap == NULL) return;
    const RECT area = drawing_area(context);
    const DWORD line = pixel_value(context, context->pen->colour);
    const DWORD fill = pixel_value(context, context->brush->colour);
    for (int y = bounds.top; y < bounds.bottom; ++y) {
        for (int x = bounds.left; x < bounds.right; ++x) {
            if (!inside(x, y)) continue;
            const bool edge = !inside(x - 1, y) || !inside(x + 1, y) || !inside(x, y - 1) || !inside(x, y + 1);
            if (edge && !context->pen->empty) put_pixel(context, area, x, y, line);
            else if (!context->brush->empty) put_pixel(context, area, x, y, fill);
        }
    }
}

static bool in_ellipse(const RECT &bounds, int x, int y) {
    const double across = (2.0 * x + 1 - bounds.left - bounds.right) / (bounds.right - bounds.left);
    const double down = (2.0 * y + 1 - bounds.top - bounds.bottom) / (bounds.bottom - bounds.top);
    return across * across + down * down <= 1.0;
}

BOOL WINAPI Ellipse(HDC dc, INT left, INT top, INT right, INT bottom) {
    const RECT bounds = {left, top, right, bottom};
    draw_shape(dc, bounds, [&](int x, int y) { return in_ellipse(bounds, x, y); });
    return TRUE;
}

static int arc_direction = AD_COUNTERCLOCKWISE;
INT WINAPI SetArcDirection(HDC, INT direction) { return std::exchange(arc_direction, direction); }

BOOL WINAPI Pie(HDC dc, INT left, INT top, INT right, INT bottom, INT start_x, INT start_y, INT end_x, INT end_y) {
    const RECT bounds = {left, top, right, bottom};
    const double middle_x = (left + right) / 2.0, middle_y = (top + bottom) / 2.0;
    double start = atan2(start_y - middle_y, start_x - middle_x);  // grows clockwise, since y points down
    double end = atan2(end_y - middle_y, end_x - middle_x);
    if (arc_direction == AD_COUNTERCLOCKWISE) std::swap(start, end);
    if (end <= start) end += 2 * M_PI;
    draw_shape(dc, bounds, [&](int x, int y) {
        double angle = atan2(y + 0.5 - middle_y, x + 0.5 - middle_x);
        if (angle < start) angle += 2 * M_PI;
        return angle <= end && in_ellipse(bounds, x, y);
    });
    return TRUE;
}

// Regions and rectangles

HRGN WINAPI CreateRectRgnIndirect(const RECT *area) {
    Region *region = new Region;
    region->area = *area;
    return (HRGN) static_cast<Object *>(region);
}

INT WINAPI SelectClipRgn(HDC dc, HRGN handle) {
    Context *context = context_of(dc);
    context->clipped = handle != NULL;
    if (handle) context->clip = static_cast<Region *>((Object *)handle)->area;
    return SIMPLEREGION;
}

BOOL WINAPI SetRect(LPRECT rect, INT left, INT top, INT right, INT bottom) {
    *rect = {left, top, right, bottom};
    return TRUE;
}
BOOL WINAPI IsRectEmpty(const RECT *rect) { return rect->left >= rect->right || rect->top >= rect->bottom; }
BOOL WINAPI EqualRect(const RECT *a, const RECT *b) { return memcmp(a, b, sizeof *a) == 0; }
BOOL WINAPI PtInRect(const RECT *rect, POINT point) {
    return point.x >= rect->left && point.x < rect->right && point.y >= rect->top && point.y < rect->bottom;
}
BOOL WINAPI IntersectRect(LPRECT result, const RECT *a, const RECT *b) {
    const RECT both = {std::max(a->left, b->left), std::max(a->top, b->top), std::min(a->right, b->right),
                       std::min(a->bottom, b->bottom)};
    if (IsRectEmpty(a) || IsRectEmpty(b) || IsRectEmpty(&both)) {
        *result = {0, 0, 0, 0};
        return FALSE;
    }
    *result = both;
    return TRUE;
}
BOOL WINAPI UnionRect(LPRECT result, const RECT *a, const RECT *b) {
    if (IsRectEmpty(a)) *result = *b;
    else if (IsRectEmpty(b)) *result = *a;
    else *result = {std::min(a->left, b->left), std::min(a->top, b->top), std::max(a->right, b->right),
                    std::max(a->bottom, b->bottom)};
    if (IsRectEmpty(result)) *result = {0, 0, 0, 0};
    return !IsRectEmpty(result);
}

// Palettes. The screen has true colour, so they only translate colour numbers.

HPALETTE WINAPI CreatePalette(const LOGPALETTE *wanted) {
    Palette *palette = new Palette;
    memset(palette->entries, 0, sizeof palette->entries);
    memcpy(palette->entries, wanted->palPalEntry, std::min<int>(wanted->palNumEntries, 256) * sizeof(PALETTEENTRY));
    return (HPALETTE) static_cast<Object *>(palette);
}

BOOL WINAPI AnimatePalette(HPALETTE handle, UINT first, UINT count, const PALETTEENTRY *entries) {
    Palette *palette = static_cast<Palette *>((Object *)handle);
    for (UINT i = 0; i < count && first + i < 256; ++i) palette->entries[first + i] = entries[i];
    return TRUE;
}

UINT WINAPI GetPaletteEntries(HPALETTE handle, UINT first, UINT count, LPPALETTEENTRY entries) {
    if (handle == NULL) return 0;
    const Palette *palette = static_cast<Palette *>((Object *)handle);
    for (UINT i = 0; i < count && first + i < 256; ++i) entries[i] = palette->entries[first + i];
    return count;
}

HPALETTE WINAPI SelectPalette(HDC dc, HPALETTE handle, BOOL) {
    Palette *palette = handle ? static_cast<Palette *>((Object *)handle) : NULL;
    Palette *before = std::exchange(context_of(dc)->palette, palette);
    return before ? (HPALETTE) static_cast<Object *>(before) : NULL;
}

UINT WINAPI RealizePalette(HDC) { return 0; }
UINT WINAPI SetSystemPaletteUse(HDC, UINT) { return SYSPAL_STATIC; }
UINT WINAPI GetSystemPaletteEntries(HDC, UINT, UINT, LPPALETTEENTRY) { return 0; }

INT WINAPI GetDeviceCaps(HDC, INT which) {
    switch (which) {
    case PLANES: return 1;
    case BITSPIXEL: return 32;
    case HORZRES: return screen->width;
    case VERTRES: return screen->height;
    case LOGPIXELSX:
    case LOGPIXELSY: return 96;
    default: return 0;
    }
}
