// Fonts with FreeType: hinted and without grey, as Windows draws text in 256 colours.
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_MODULE_H
#include FT_OUTLINE_H
#include FT_TRUETYPE_TABLES_H
#include <math.h>
#include <string.h>

#include "win32.h"

namespace {
struct Glyph {
    int left, top, width, height, advance;
    std::vector<BYTE> pixels;
};
}  // namespace

struct win32::Font : Object {
    FT_Face face;
    int size;
    bool bold, italic, underline;
    int ascent, descent, internal_leading, external_leading;
    std::map<int, Glyph> glyphs;
};

static FT_Library library;
static std::map<std::string, std::string> resources;  // .fot file -> font file
static std::vector<FT_Face> faces;

static FT_Face load_face(const std::string &path) {
    if (library == NULL) {
        FT_Init_FreeType(&library);
        FT_UInt version = 35;  // full hinting, as in Windows at the time
        FT_Property_Set(library, "truetype", "interpreter-version", &version);
    }
    FT_Face face;
    if (FT_New_Face(library, path.c_str(), 0, &face) != 0) return NULL;
    faces.push_back(face);
    return face;
}

static FT_Face find_face(const char *name) {
    for (FT_Face face : faces) {
        if (face->family_name && strcasecmp(face->family_name, name) == 0) return face;
    }
    return NULL;
}

BOOL WINAPI CreateScalableFontResourceA(DWORD, LPCSTR resource, LPCSTR file, LPCSTR folder) {
    std::string path = host_path(file);
    if (path[0] != '/' && path.find(':') == std::string::npos) path = host_path(folder) + "/" + path;
    resources[resource] = path;
    return TRUE;
}

int WINAPI AddFontResourceA(LPCSTR resource) {
    auto found = resources.find(resource);
    if (found == resources.end()) return 0;
    static std::map<std::string, FT_Face> loaded;
    FT_Face &face = loaded[found->second];
    if (face == NULL) face = load_face(found->second);
    return face != NULL;
}

BOOL WINAPI RemoveFontResourceA(LPCSTR) { return TRUE; }  // other fonts may still use the face

static int scaled(FT_Face face, int size, int units) {
    return (int)lround((double)units * size / face->units_per_EM);
}

HFONT WINAPI CreateFontIndirectA(const LOGFONTA *wanted) {
    FT_Face face = find_face(wanted->lfFaceName);
    if (face == NULL) face = find_face("Arial Narrow");
    if (face == NULL) face = load_face(host_path("arialn.ttf"));  // stands in for the fonts of Windows
    if (face == NULL && !faces.empty()) face = faces[0];
    if (face == NULL) {
        fprintf(stderr, "opensmacx: no font for \"%s\" and no arialn.ttf in the game's folder\n", wanted->lfFaceName);
        return NULL;
    }
    int win_ascent = face->ascender, win_descent = -face->descender;
    if (TT_OS2 *table = (TT_OS2 *)FT_Get_Sfnt_Table(face, FT_SFNT_OS2)) {
        win_ascent = table->usWinAscent;
        win_descent = table->usWinDescent;
    }
    Font *font = new Font;
    font->face = face;
    font->size = -wanted->lfHeight;
    if (wanted->lfHeight > 0)
        font->size = (int)lround((double)wanted->lfHeight * face->units_per_EM / (win_ascent + win_descent));
    if (font->size <= 0) font->size = 12;
    font->bold = wanted->lfWeight >= 600 && !(face->style_flags & FT_STYLE_FLAG_BOLD);
    font->italic = wanted->lfItalic && !(face->style_flags & FT_STYLE_FLAG_ITALIC);
    font->underline = wanted->lfUnderline;
    font->ascent = scaled(face, font->size, win_ascent);
    font->descent = scaled(face, font->size, win_descent);
    font->internal_leading = font->ascent + font->descent - font->size;
    font->external_leading = 0;
    if (TT_HoriHeader *header = (TT_HoriHeader *)FT_Get_Sfnt_Table(face, FT_SFNT_HHEA)) {
        const int extra = header->Line_Gap - ((win_ascent + win_descent) - (header->Ascender - header->Descender));
        font->external_leading = std::max(0, scaled(face, font->size, extra));
    }
    return (HFONT) static_cast<Object *>(font);
}

Font *default_font() {
    static Font *font;
    if (font == NULL) {
        LOGFONTA wanted = {};
        wanted.lfHeight = -13;
        font = static_cast<Font *>((Object *)CreateFontIndirectA(&wanted));
    }
    return font;
}

static int unicode(BYTE character) {
    static const unsigned short upper[32] = {
        0x20AC, 0x81,   0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021, 0x02C6, 0x2030, 0x0160,
        0x2039, 0x0152, 0x8D,   0x017D, 0x8F,   0x90,   0x2018, 0x2019, 0x201C, 0x201D, 0x2022,
        0x2013, 0x2014, 0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x9D,   0x017E, 0x0178};
    return character >= 0x80 && character < 0xA0 ? upper[character - 0x80] : character;
}

static const Glyph &glyph_of(Font *font, BYTE character) {
    auto found = font->glyphs.find(character);
    if (found != font->glyphs.end()) return found->second;
    Glyph glyph = {0, 0, 0, 0, 0, {}};
    FT_Face face = font->face;
    FT_Set_Pixel_Sizes(face, 0, font->size);
    if (FT_Load_Char(face, unicode(character), FT_LOAD_TARGET_MONO | FT_LOAD_NO_BITMAP) == 0) {
        FT_GlyphSlot slot = face->glyph;
        glyph.advance = (int)((slot->advance.x + 32) >> 6);
        if (font->italic) {
            FT_Matrix slant = {0x10000, 0x5800, 0, 0x10000};
            FT_Outline_Transform(&slot->outline, &slant);
        }
        if (FT_Render_Glyph(slot, FT_RENDER_MODE_MONO) == 0) {
            const FT_Bitmap &bitmap = slot->bitmap;
            const int extra = font->bold ? 1 : 0;  // Windows also makes a bold font by drawing twice
            glyph.left = slot->bitmap_left;
            glyph.top = slot->bitmap_top;
            glyph.width = bitmap.width + extra;
            glyph.height = bitmap.rows;
            glyph.pixels.assign(glyph.width * glyph.height, 0);
            for (int y = 0; y < glyph.height; ++y) {
                for (int x = 0; x < (int)bitmap.width; ++x) {
                    if (bitmap.buffer[y * bitmap.pitch + x / 8] & (0x80 >> (x % 8))) {
                        glyph.pixels[y * glyph.width + x] = 1;
                        glyph.pixels[y * glyph.width + x + extra] = 1;
                    }
                }
            }
        }
        if (font->bold) ++glyph.advance;
    }
    return font->glyphs[character] = glyph;
}

BOOL WINAPI GetTextExtentPoint32A(HDC handle, LPCSTR text, INT length, LPSIZE size) {
    Font *font = static_cast<Context *>((Object *)handle)->font;
    size->cx = 0;
    size->cy = font->ascent + font->descent;
    for (int i = 0; i < length; ++i) size->cx += glyph_of(font, text[i]).advance;
    return TRUE;
}

BOOL WINAPI GetTextMetricsA(HDC handle, LPTEXTMETRICA metrics) {
    Font *font = static_cast<Context *>((Object *)handle)->font;
    memset(metrics, 0, sizeof *metrics);
    metrics->tmHeight = font->ascent + font->descent;
    metrics->tmAscent = font->ascent;
    metrics->tmDescent = font->descent;
    metrics->tmInternalLeading = font->internal_leading;
    metrics->tmExternalLeading = font->external_leading;
    metrics->tmAveCharWidth = glyph_of(font, 'x').advance;
    metrics->tmMaxCharWidth = scaled(font->face, font->size, font->face->max_advance_width);
    metrics->tmWeight = font->bold ? 700 : 400;
    return TRUE;
}

void draw_text(Context *context, int x, int y, const char *text, int length) {
    Font *font = context->font;
    const RECT area = drawing_area(context);
    const DWORD value = pixel_value(context, context->text_colour);
    if ((context->align & TA_BASELINE) != TA_BASELINE) y += font->ascent;
    const int start = x;
    for (int i = 0; i < length; ++i) {
        const Glyph &glyph = glyph_of(font, text[i]);
        for (int row = 0; row < glyph.height; ++row) {
            for (int column = 0; column < glyph.width; ++column) {
                if (glyph.pixels[row * glyph.width + column])
                    put_pixel(context, area, x + glyph.left + column, y - glyph.top + row, value);
            }
        }
        x += glyph.advance;
    }
    if (font->underline) {
        for (int at = start; at < x; ++at) put_pixel(context, area, at, y + 1, value);
    }
}
