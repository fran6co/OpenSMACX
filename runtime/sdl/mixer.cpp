#include "mixer.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <mpg123.h>
#include <stdint.h>
#include <string.h>

#include <algorithm>
#include <map>

std::recursive_mutex mixer_lock;
float mixer_volume = 1;
bool mixer_paused;
static std::vector<Source *> sources;
static SDL_AudioStream *output;

// Files

static uint32_t number(const std::vector<uint8_t> &file, size_t at) {
    uint32_t value;
    memcpy(&value, &file[at], 4);
    return value;
}

static bool read_wav(const std::vector<uint8_t> &file, Sample *sample) {
    if (file.size() < 12 || memcmp(&file[0], "RIFF", 4) != 0 || memcmp(&file[8], "WAVE", 4) != 0) return false;
    int bits = 0;
    for (size_t at = 12; at + 8 <= file.size();) {
        const size_t body = at + 8;
        const size_t size = std::min<size_t>(number(file, at + 4), file.size() - body);
        if (memcmp(&file[at], "fmt ", 4) == 0 && size >= 16) {
            if ((number(file, body) & 0xFFFF) != 1) return false;  // only PCM
            sample->channels = number(file, body) >> 16;
            sample->rate = number(file, body + 4);
            bits = number(file, body + 12) >> 16;
        } else if (memcmp(&file[at], "data", 4) == 0) {
            if (bits == 16) {
                sample->data.resize(size / 2);
                for (size_t i = 0; i < size / 2; ++i)
                    sample->data[i] = (int16_t)(file[body + 2 * i] | file[body + 2 * i + 1] << 8) / 32768.0f;
            } else if (bits == 8) {
                sample->data.resize(size);
                for (size_t i = 0; i < size; ++i) sample->data[i] = (file[body + i] - 128) / 128.0f;
            } else {
                return false;
            }
        } else if (memcmp(&file[at], "smpl", 4) == 0 && size >= 36) {
            sample->note = number(file, body + 12);
            if (number(file, body + 28) > 0 && size >= 60) {
                sample->loop_start = number(file, body + 44);
                sample->loop_end = number(file, body + 48) + 1;
            }
        }
        at = body + size + (size & 1);
    }
    return bits != 0;
}

static bool read_mp3(const std::vector<uint8_t> &file, Sample *sample) {
    static const bool ready = mpg123_init() == MPG123_OK;
    mpg123_handle *decoder = ready ? mpg123_new(NULL, NULL) : NULL;
    if (decoder == NULL) return false;
    mpg123_param(decoder, MPG123_ADD_FLAGS, MPG123_FORCE_FLOAT | MPG123_QUIET, 0);
    mpg123_open_feed(decoder);
    mpg123_feed(decoder, &file[0], file.size());
    long rate = 0;
    int channels = 0, encoding = 0;
    for (;;) {
        unsigned char *bytes = NULL;
        size_t size = 0;
        off_t frame;
        const int result = mpg123_decode_frame(decoder, &frame, &bytes, &size);
        if (result == MPG123_NEW_FORMAT) mpg123_getformat(decoder, &rate, &channels, &encoding);
        else if (result != MPG123_OK) break;
        if (size > 0) sample->data.insert(sample->data.end(), (float *)bytes, (float *)(bytes + size));
    }
    mpg123_delete(decoder);
    sample->rate = rate;
    sample->channels = channels;
    return rate > 0 && channels > 0;
}

std::shared_ptr<Sample> load_sample(const std::string &path) {
    static std::map<std::string, std::weak_ptr<Sample>> known;
    static std::mutex known_lock;
    std::lock_guard<std::mutex> guard(known_lock);
    if (std::shared_ptr<Sample> sample = known[path].lock()) return sample;
    size_t size;
    void *bytes = SDL_LoadFile(path.c_str(), &size);
    if (bytes == NULL) return NULL;
    const std::vector<uint8_t> file((uint8_t *)bytes, (uint8_t *)bytes + size);
    SDL_free(bytes);
    std::shared_ptr<Sample> sample = std::make_shared<Sample>();
    if (file.empty() || (!read_wav(file, sample.get()) && !read_mp3(file, sample.get()))) return NULL;
    if (sample->channels < 1 || sample->channels > 2 || sample->rate <= 0) return NULL;
    sample->frames = sample->data.size() / sample->channels;
    if (sample->loop_end > sample->frames || sample->loop_start >= sample->loop_end)
        sample->loop_start = sample->loop_end = 0;
    known[path] = sample;
    return sample;
}

// Voices

void Voice::set_pan(int pan) {
    left = pan > 0 ? 1 - pan / 63.0f : 1;
    right = pan < 0 ? 1 + pan / 64.0f : 1;
}

void Voice::fade(float to, unsigned milliseconds) {
    const float steps = std::max(1.0f, milliseconds * (MIXER_RATE / 1000.0f));
    level_end = to;
    level_step = (to - level) / steps;
    if (level_step == 0) level = to;
}

bool Voice::mix(float *out, int frames) {
    const Sample &from = *sample;
    const double step = pitch * from.rate / MIXER_RATE;
    for (int i = 0; i < frames; ++i) {
        if (loop_end > loop_start) {
            while (position >= loop_end) position -= loop_end - loop_start;
        }
        const size_t at = (size_t)position;
        if (at >= from.frames) return false;
        size_t next = at + 1;
        if (next == loop_end && loop_end > loop_start) next = loop_start;
        if (next >= from.frames) next = at;
        const float part = position - at;
        const float *a = &from.data[at * from.channels];
        const float *b = &from.data[next * from.channels];
        const int second = from.channels - 1;
        out[2 * i] += (a[0] + (b[0] - a[0]) * part) * left * level;
        out[2 * i + 1] += (a[second] + (b[second] - a[second]) * part) * right * level;
        position += step;
        if (level_step != 0) {
            level += level_step;
            if (level_step > 0 ? level >= level_end : level <= level_end) {
                level = level_end;
                level_step = 0;
            }
        }
        if (level_step == 0 && level_end == 0) return false;
    }
    return true;
}

// Output

static std::vector<float> all, films;  // used only in fill

static void SDLCALL fill(void *, SDL_AudioStream *stream, int wanted, int) {
    while (wanted > 0) {
        const int frames = std::min(512, (wanted + 7) / 8);
        all.assign(frames * 2, 0);
        films.assign(frames * 2, 0);
        {
            std::lock_guard<std::recursive_mutex> guard(mixer_lock);
            for (Source *source : sources) {
                if (source->film) source->mix(&films[0], frames);
                else if (!mixer_paused) source->mix(&all[0], frames);
            }
        }
        for (int i = 0; i < frames * 2; ++i) all[i] = std::max(-1.0f, std::min(1.0f, all[i] * mixer_volume + films[i]));
        SDL_PutAudioStreamData(stream, &all[0], frames * 8);
        wanted -= frames * 8;
    }
}

// Ends the sound before the data above goes, when the program ends.
static struct Closer {
    ~Closer() { SDL_DestroyAudioStream(output); }
} closer;

bool open_mixer() {
    if (output) return true;
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "opensmacx: no sound: %s\n", SDL_GetError());
        return false;
    }
    const SDL_AudioSpec format = {SDL_AUDIO_F32, 2, MIXER_RATE};
    output = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, fill, NULL);
    if (output == NULL) {
        fprintf(stderr, "opensmacx: no sound: %s\n", SDL_GetError());
        return false;
    }
    SDL_ResumeAudioStreamDevice(output);
    return true;
}

void add_source(Source *source) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    if (std::find(sources.begin(), sources.end(), source) == sources.end()) sources.push_back(source);
}

void remove_source(Source *source) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    sources.erase(std::remove(sources.begin(), sources.end(), source), sources.end());
}
