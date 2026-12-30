// DirectSound, as far as the film player needs it: a ring of samples that it fills while they play.
#include <math.h>

#include <algorithm>
#include <atomic>

#include "mixer.h"
#include "win32.h"

#include <mmsystem.h>
#include <dsound.h>

#define UNUSED \
    { return DSERR_UNSUPPORTED; }

namespace {

struct SoundBuffer : IDirectSoundBuffer, Source {
    std::vector<BYTE> bytes;
    DWORD rate;
    double position = 0;  // in frames
    float gain = 1;
    LONG volume = 0;
    bool playing = false, looping = false;
    std::atomic<ULONG> references{1};

    SoundBuffer(DWORD size, DWORD rate) : bytes(size), rate(rate) {
        film = true;
        add_source(this);
    }
    ~SoundBuffer() { remove_source(this); }

    void mix(float *out, int frames) override {
        const size_t count = bytes.size() / 4;
        const short *data = (short *)&bytes[0];
        for (int i = 0; i < frames && playing; ++i) {
            const size_t at = (size_t)position, next = (at + 1) % count;
            const float part = position - at;
            for (int side = 0; side < 2; ++side) {
                const float a = data[2 * at + side], b = data[2 * next + side];
                out[2 * i + side] += (a + (b - a) * part) / 32768 * gain;
            }
            position += (double)rate / MIXER_RATE;
            if (position >= count) {
                position -= count;
                playing = looping;
            }
        }
    }

    HRESULT WINAPI QueryInterface(REFIID, void **) override UNUSED
    ULONG WINAPI AddRef() override { return ++references; }
    ULONG WINAPI Release() override {
        const ULONG left = --references;
        if (left == 0) delete this;
        return left;
    }
    HRESULT WINAPI GetCaps(LPDSBCAPS caps) override {
        caps->dwFlags = DSBCAPS_LOCSOFTWARE;
        caps->dwBufferBytes = bytes.size();
        return DS_OK;
    }
    HRESULT WINAPI GetCurrentPosition(LPDWORD play, LPDWORD write) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        const DWORD at = (DWORD)position * 4;
        if (play) *play = at;
        if (write) *write = (at + 4 * 512) % bytes.size();
        return DS_OK;
    }
    HRESULT WINAPI GetFormat(LPWAVEFORMATEX, DWORD, LPDWORD) override UNUSED
    HRESULT WINAPI GetVolume(LPLONG result) override {
        *result = volume;
        return DS_OK;
    }
    HRESULT WINAPI GetPan(LPLONG) override UNUSED
    HRESULT WINAPI GetFrequency(LPDWORD result) override {
        *result = rate;
        return DS_OK;
    }
    HRESULT WINAPI GetStatus(LPDWORD status) override {
        *status = playing ? DSBSTATUS_PLAYING | (looping ? DSBSTATUS_LOOPING : 0) : 0;
        return DS_OK;
    }
    HRESULT WINAPI Initialize(LPDIRECTSOUND, LPCDSBUFFERDESC) override UNUSED
    HRESULT WINAPI Lock(DWORD offset, DWORD size, LPVOID *first, LPDWORD first_size, LPVOID *second,
                        LPDWORD second_size, DWORD) override {
        if (offset >= bytes.size() || size > bytes.size()) return DSERR_INVALIDPARAM;
        *first_size = std::min<DWORD>(size, bytes.size() - offset);
        *first = &bytes[offset];
        if (second) *second = size > *first_size ? &bytes[0] : NULL;
        if (second_size) *second_size = size - *first_size;
        return DS_OK;
    }
    HRESULT WINAPI Play(DWORD, DWORD, DWORD flags) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        looping = flags & DSBPLAY_LOOPING;
        playing = true;
        return DS_OK;
    }
    HRESULT WINAPI SetCurrentPosition(DWORD at) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        position = at % bytes.size() / 4;
        return DS_OK;
    }
    HRESULT WINAPI SetFormat(LPCWAVEFORMATEX) override UNUSED
    HRESULT WINAPI SetVolume(LONG value) override {  // hundredths of a decibel
        volume = value;
        gain = powf(10, std::min(0L, value) / 2000.0f);
        return DS_OK;
    }
    HRESULT WINAPI SetPan(LONG) override { return DS_OK; }
    HRESULT WINAPI SetFrequency(DWORD value) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        if (value) rate = value;
        return DS_OK;
    }
    HRESULT WINAPI Stop() override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        playing = false;
        return DS_OK;
    }
    HRESULT WINAPI Unlock(LPVOID, DWORD, LPVOID, DWORD) override { return DS_OK; }
    HRESULT WINAPI Restore() override { return DS_OK; }
};

struct Sound : IDirectSound {
    HRESULT WINAPI QueryInterface(REFIID, void **) override UNUSED
    ULONG WINAPI AddRef() override { return 1; }
    ULONG WINAPI Release() override { return 0; }
    HRESULT WINAPI CreateSoundBuffer(LPCDSBUFFERDESC wanted, LPLPDIRECTSOUNDBUFFER result, IUnknown *) override {
        const WAVEFORMATEX *format = wanted->lpwfxFormat;
        if (format == NULL || format->nChannels != 2 || format->wBitsPerSample != 16 || wanted->dwBufferBytes < 8)
            return DSERR_BADFORMAT;
        *result = new SoundBuffer(wanted->dwBufferBytes, format->nSamplesPerSec);
        return DS_OK;
    }
    HRESULT WINAPI GetCaps(LPDSCAPS caps) override {
        caps->dwFlags = DSCAPS_PRIMARYSTEREO | DSCAPS_PRIMARY16BIT | DSCAPS_SECONDARYSTEREO | DSCAPS_SECONDARY16BIT;
        return DS_OK;
    }
    HRESULT WINAPI DuplicateSoundBuffer(LPDIRECTSOUNDBUFFER, LPLPDIRECTSOUNDBUFFER) override UNUSED
    HRESULT WINAPI SetCooperativeLevel(HWND, DWORD) override { return DS_OK; }
    HRESULT WINAPI Compact() override { return DS_OK; }
    HRESULT WINAPI GetSpeakerConfig(LPDWORD) override UNUSED
    HRESULT WINAPI SetSpeakerConfig(DWORD) override UNUSED
    HRESULT WINAPI Initialize(LPCGUID) override { return DS_OK; }
} sound;

}  // namespace

HRESULT WINAPI DirectSoundCreate(LPCGUID, LPDIRECTSOUND *result, LPUNKNOWN) {
    if (!open_mixer()) return DSERR_NODRIVER;
    *result = &sound;
    return DS_OK;
}
