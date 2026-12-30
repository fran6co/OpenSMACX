// What the film player asks of Windows: DirectDraw surfaces, and reading a file.
#include <stdio.h>
#include <string.h>

#include <algorithm>

#include "win32.h"

#include <ddraw.h>
#include <mmsystem.h>
#include <vfw.h>

#define UNUSED \
    { return DDERR_UNSUPPORTED; }

namespace {

// Everything here lives until the next film starts, because the player still holds pointers after it let go.
struct Surface;
static std::vector<Surface *> surfaces;
static Surface *front;
static std::mutex surface_lock;

struct Clipper : IDirectDrawClipper {  // the player draws only inside the film's screen
    HRESULT WINAPI QueryInterface(REFIID, void **) override UNUSED
    ULONG WINAPI AddRef() override { return 1; }
    ULONG WINAPI Release() override { return 0; }
    HRESULT WINAPI GetClipList(LPRECT, LPRGNDATA, LPDWORD) override UNUSED
    HRESULT WINAPI GetHWnd(HWND *) override UNUSED
    HRESULT WINAPI Initialize(IDirectDraw *, DWORD) override UNUSED
    HRESULT WINAPI IsClipListChanged(BOOL *) override UNUSED
    HRESULT WINAPI SetClipList(LPRGNDATA, DWORD) override { return DD_OK; }
    HRESULT WINAPI SetHWnd(DWORD, HWND) override { return DD_OK; }
};
static Clipper clipper;

// The first version of the interface has the same functions in the same order, so one object serves as both.
struct Surface : IDirectDrawSurface2 {
    Bitmap *bitmap;
    Surface *back = NULL;

    Surface(int width, int height) : bitmap(new Bitmap(width, height, 4, true)) {}
    virtual ~Surface() { delete bitmap; }

    void changed() {
        if (this == front) show_film(bitmap);
    }
    RECT all() const { return {0, 0, bitmap->width, bitmap->height}; }

    HRESULT WINAPI QueryInterface(REFIID, void **result) override {
        *result = this;
        return DD_OK;
    }
    ULONG WINAPI AddRef() override { return 1; }
    ULONG WINAPI Release() override { return 0; }
    HRESULT WINAPI AddAttachedSurface(IDirectDrawSurface2 *) override UNUSED
    HRESULT WINAPI AddOverlayDirtyRect(LPRECT) override UNUSED
    HRESULT WINAPI Blt(RECT *to, IDirectDrawSurface2 *source, RECT *from, DWORD flags, DDBLTFX *effects) override {
        const RECT area = to ? *to : all();
        const int width = area.right - area.left, height = area.bottom - area.top;
        if (width <= 0 || height <= 0) return DDERR_INVALIDRECT;
        const Surface *other = static_cast<Surface *>(source);
        const RECT piece = from ? *from : other ? other->all() : all();
        for (int y = std::max(0L, area.top); y < std::min<int>(area.bottom, bitmap->height); ++y) {
            DWORD *line = (DWORD *)bitmap->row(y);
            const int source_y = piece.top + (y - area.top) * (piece.bottom - piece.top) / height;
            if (other && (source_y < 0 || source_y >= other->bitmap->height)) continue;
            const DWORD *source_line = other ? (DWORD *)other->bitmap->row(source_y) : NULL;
            for (int x = std::max(0L, area.left); x < std::min<int>(area.right, bitmap->width); ++x) {
                const int source_x = piece.left + (x - area.left) * (piece.right - piece.left) / width;
                if (flags & DDBLT_COLORFILL) line[x] = effects->dwFillColor;
                else if (other && source_x >= 0 && source_x < other->bitmap->width) line[x] = source_line[source_x];
            }
        }
        changed();
        return DD_OK;
    }
    HRESULT WINAPI BltBatch(DDBLTBATCH *, DWORD, DWORD) override UNUSED
    HRESULT WINAPI BltFast(DWORD x, DWORD y, IDirectDrawSurface2 *source, RECT *from, DWORD) override {
        const RECT piece = from ? *from : static_cast<Surface *>(source)->all();
        RECT to = {(LONG)x, (LONG)y, (LONG)x + piece.right - piece.left, (LONG)y + piece.bottom - piece.top};
        return Blt(&to, source, from, 0, NULL);
    }
    HRESULT WINAPI DeleteAttachedSurface(DWORD, IDirectDrawSurface2 *) override UNUSED
    HRESULT WINAPI EnumAttachedSurfaces(void *, LPDDENUMSURFACESCALLBACK) override UNUSED
    HRESULT WINAPI EnumOverlayZOrders(DWORD, void *, LPDDENUMSURFACESCALLBACK) override UNUSED
    HRESULT WINAPI Flip(IDirectDrawSurface2 *, DWORD) override {
        if (back == NULL) return DDERR_NOTFLIPPABLE;
        std::swap(bitmap->bits, back->bitmap->bits);
        changed();
        return DD_OK;
    }
    HRESULT WINAPI GetAttachedSurface(DDSCAPS *, IDirectDrawSurface2 **result) override {
        *result = back;
        return back ? DD_OK : DDERR_NOTFOUND;
    }
    HRESULT WINAPI GetBltStatus(DWORD) override { return DD_OK; }
    HRESULT WINAPI GetCaps(DDSCAPS *caps) override {
        caps->dwCaps = this == front ? DDSCAPS_PRIMARYSURFACE : DDSCAPS_OFFSCREENPLAIN;
        return DD_OK;
    }
    HRESULT WINAPI GetClipper(IDirectDrawClipper **) override UNUSED
    HRESULT WINAPI GetColorKey(DWORD, DDCOLORKEY *) override UNUSED
    HRESULT WINAPI GetDC(HDC *result) override {
        *result = CreateCompatibleDC(NULL);
        static_cast<Context *>((Object *)*result)->bitmap = bitmap;
        return DD_OK;
    }
    HRESULT WINAPI GetFlipStatus(DWORD) override { return DD_OK; }
    HRESULT WINAPI GetOverlayPosition(LPLONG, LPLONG) override UNUSED
    HRESULT WINAPI GetPalette(IDirectDrawPalette **) override UNUSED
    HRESULT WINAPI GetPixelFormat(DDPIXELFORMAT *format) override {
        memset(format, 0, sizeof *format);
        format->dwSize = sizeof *format;
        format->dwFlags = DDPF_RGB;
        format->dwRGBBitCount = 32;
        format->dwRBitMask = 0xFF0000;
        format->dwGBitMask = 0xFF00;
        format->dwBBitMask = 0xFF;
        return DD_OK;
    }
    HRESULT WINAPI GetSurfaceDesc(DDSURFACEDESC *result) override {
        memset(result, 0, sizeof *result);
        result->dwSize = sizeof *result;
        result->dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PITCH | DDSD_LPSURFACE | DDSD_PIXELFORMAT | DDSD_CAPS;
        result->dwWidth = bitmap->width;
        result->dwHeight = bitmap->height;
        result->lPitch = bitmap->pitch;
        result->lpSurface = bitmap->bits;
        GetPixelFormat(&result->ddpfPixelFormat);
        return GetCaps(&result->ddsCaps);
    }
    HRESULT WINAPI Initialize(IDirectDraw *, DDSURFACEDESC *) override UNUSED
    HRESULT WINAPI IsLost() override { return DD_OK; }
    HRESULT WINAPI Lock(RECT *, DDSURFACEDESC *result, DWORD, HANDLE) override { return GetSurfaceDesc(result); }
    HRESULT WINAPI ReleaseDC(HDC dc) override {
        DeleteDC(dc);
        changed();
        show_screen(true);
        return DD_OK;
    }
    HRESULT WINAPI Restore() override { return DD_OK; }
    HRESULT WINAPI SetClipper(IDirectDrawClipper *) override { return DD_OK; }
    HRESULT WINAPI SetColorKey(DWORD, DDCOLORKEY *) override UNUSED
    HRESULT WINAPI SetOverlayPosition(LONG, LONG) override UNUSED
    HRESULT WINAPI SetPalette(IDirectDrawPalette *) override UNUSED
    HRESULT WINAPI Unlock(void *) override {
        changed();
        return DD_OK;
    }
    HRESULT WINAPI UpdateOverlay(RECT *, IDirectDrawSurface2 *, RECT *, DWORD, DDOVERLAYFX *) override UNUSED
    HRESULT WINAPI UpdateOverlayDisplay(DWORD) override UNUSED
    HRESULT WINAPI UpdateOverlayZOrder(DWORD, IDirectDrawSurface2 *) override UNUSED
    HRESULT WINAPI GetDDInterface(void **) override UNUSED
    HRESULT WINAPI PageLock(DWORD) override { return DD_OK; }
    HRESULT WINAPI PageUnlock(DWORD) override { return DD_OK; }
};

static int mode_width, mode_height;

template <class Interface>
struct Draw : Interface {
    HRESULT WINAPI QueryInterface(REFIID wanted, void **result) override;
    ULONG WINAPI AddRef() override { return 1; }
    ULONG WINAPI Release() override { return 0; }
    HRESULT WINAPI Compact() override { return DD_OK; }
    HRESULT WINAPI CreateClipper(DWORD, IDirectDrawClipper **result, IUnknown *) override {
        *result = &clipper;
        return DD_OK;
    }
    HRESULT WINAPI CreatePalette(DWORD, PALETTEENTRY *, IDirectDrawPalette **, IUnknown *) override UNUSED
    HRESULT WINAPI CreateSurface(DDSURFACEDESC *wanted, IDirectDrawSurface **result, IUnknown *) override {
        if (wanted->dwFlags & DDSD_PIXELFORMAT) return DDERR_INVALIDPIXELFORMAT;  // the player then uses plain colours
        const bool primary = wanted->ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE;
        const int width = primary ? mode_width : wanted->dwWidth, height = primary ? mode_height : wanted->dwHeight;
        if (width <= 0 || height <= 0) return DDERR_INVALIDPARAMS;
        std::lock_guard<std::mutex> guard(surface_lock);
        Surface *surface = new Surface(width, height);
        surfaces.push_back(surface);
        if (primary) {
            surface->back = new Surface(width, height);
            surfaces.push_back(surface->back);
            front = surface;
        }
        *result = (IDirectDrawSurface *)static_cast<IDirectDrawSurface2 *>(surface);
        return DD_OK;
    }
    HRESULT WINAPI DuplicateSurface(IDirectDrawSurface *, IDirectDrawSurface **) override UNUSED
    HRESULT WINAPI EnumDisplayModes(DWORD, DDSURFACEDESC *, void *, LPDDENUMMODESCALLBACK) override UNUSED
    HRESULT WINAPI EnumSurfaces(DWORD, DDSURFACEDESC *, void *, LPDDENUMSURFACESCALLBACK) override UNUSED
    HRESULT WINAPI FlipToGDISurface() override { return DD_OK; }
    HRESULT WINAPI GetCaps(DDCAPS *driver, DDCAPS *) override {
        const DWORD size = driver->dwSize;
        memset(driver, 0, size);
        driver->dwSize = size;
        return DD_OK;
    }
    HRESULT WINAPI GetDisplayMode(DDSURFACEDESC *) override UNUSED
    HRESULT WINAPI GetFourCCCodes(LPDWORD, LPDWORD) override UNUSED
    HRESULT WINAPI GetGDISurface(IDirectDrawSurface **) override UNUSED
    HRESULT WINAPI GetMonitorFrequency(LPDWORD) override UNUSED
    HRESULT WINAPI GetScanLine(LPDWORD) override UNUSED
    HRESULT WINAPI GetVerticalBlankStatus(BOOL *) override UNUSED
    HRESULT WINAPI Initialize(GUID *) override { return DD_OK; }
    HRESULT WINAPI RestoreDisplayMode() override {
        show_film(NULL);
        return DD_OK;
    }
    HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) override { return DD_OK; }
    HRESULT WINAPI WaitForVerticalBlank(DWORD, HANDLE) override { return DD_OK; }
};

struct Draw1 : Draw<IDirectDraw> {
    HRESULT WINAPI SetDisplayMode(DWORD, DWORD, DWORD) override UNUSED
};
struct Draw2 : Draw<IDirectDraw2> {
    HRESULT WINAPI SetDisplayMode(DWORD width, DWORD height, DWORD depth, DWORD, DWORD) override {
        if (depth != 32) return DDERR_INVALIDMODE;  // the player asks for this one, too
        mode_width = width;
        mode_height = height;
        return DD_OK;
    }
    HRESULT WINAPI GetAvailableVidMem(DDSCAPS *, DWORD *, DWORD *) override UNUSED
};
static Draw1 draw1;
static Draw2 draw2;

template <class Interface>
HRESULT WINAPI Draw<Interface>::QueryInterface(REFIID wanted, void **result) {
    if (IsEqualGUID(wanted, IID_IDirectDraw2)) *result = &draw2;
    else *result = &draw1;
    return DD_OK;
}

}  // namespace

HRESULT WINAPI DirectDrawCreate(GUID *, LPDIRECTDRAW *result, IUnknown *) {
    std::lock_guard<std::mutex> guard(surface_lock);
    front = NULL;
    for (Surface *surface : surfaces) delete surface;
    surfaces.clear();
    *result = &draw1;
    return DD_OK;
}
HRESULT WINAPI DirectDrawEnumerateA(LPDDENUMCALLBACKA, LPVOID) { return DD_OK; }

// Files

namespace {
struct MediaFile : Object {
    FILE *file;
};
}  // namespace
static FILE *file_of(HMMIO handle) { return static_cast<MediaFile *>((Object *)handle)->file; }

HMMIO WINAPI mmioOpenA(LPSTR name, LPMMIOINFO, DWORD) {
    FILE *file = fopen(name, "rb");
    if (file == NULL) return NULL;
    MediaFile *result = new MediaFile;
    result->file = file;
    return (HMMIO) static_cast<Object *>(result);
}
MMRESULT WINAPI mmioClose(HMMIO handle, UINT) {
    fclose(file_of(handle));
    delete (Object *)handle;
    return MMSYSERR_NOERROR;
}
LONG WINAPI mmioRead(HMMIO handle, HPSTR to, LONG size) { return fread(to, 1, size, file_of(handle)); }
LONG WINAPI mmioSeek(HMMIO handle, LONG offset, INT from) {
    return fseek(file_of(handle), offset, from) == 0 ? ftell(file_of(handle)) : -1;
}
MMRESULT WINAPI mmioSetBuffer(HMMIO, LPSTR, LONG, UINT) { return MMSYSERR_NOERROR; }

// Films in .avi files need codecs that exist only for Windows. The game has none of these files.
MMRESULT WINAPI mmioDescend(HMMIO, LPMMCKINFO, const MMCKINFO *, UINT) { return MMIOERR_CHUNKNOTFOUND; }
MMRESULT WINAPI mmioAscend(HMMIO, LPMMCKINFO, UINT) { return MMIOERR_CANNOTSEEK; }
HIC WINAPI ICOpen(DWORD, DWORD, UINT) { return NULL; }
LRESULT WINAPI ICClose(HIC) { return ICERR_OK; }
LRESULT WINAPI ICSendMessage(HIC, UINT, DWORD_PTR, DWORD_PTR) { return ICERR_UNSUPPORTED; }
