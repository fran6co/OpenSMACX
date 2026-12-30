// In place of the game's sound library, soundx.dll. The game asks it for objects and calls them
// through the tables of its own classes, so these derive from them.
#include <math.h>
#include <string.h>

#include <algorithm>
#include <list>

#include "win32/mixer.h"
#include "win32/score.h"
#define NOMINMAX
#include <windows.h>
#include <mmsystem.h>
#include <dsound.h>

#undef select  // Wine's headers forbid the name after the C library's, but the game has a function of that name

#include "midi.h"
#include "wave.h"

std::string linux_path(const char *path);

// The library's error numbers
enum { OK, NOT_FOUND = 10, UNSUPPORTED = 11, NO_DEVICE = 0x14 };

static float gain_of(int volume) { return powf(std::max(0, std::min(127, volume)) / 127.0f, logf(10) / 2); }

class PlayingWave : public Wave, public Source {
  public:
    explicit PlayingWave(const char *name) : name_(name ? name : "") {}
    ~PlayingWave() { remove_source(this); }

    int load(const char *name) override {
        voice_.sample = load_sample(linux_path(name));
        return voice_.sample ? OK : NOT_FOUND;
    }
    int load() override { return load(name_.c_str()); }
    int reload() override { return load(); }
    int unload() override {
        stop();
        forget(this);
        return OK;
    }
    int is_loaded() override { return voice_.sample != NULL; }

    int play() override {
        if (!voice_.sample && load() != OK) return NO_DEVICE;
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        voice_.position = 0;
        voice_.level = voice_.level_end = 1;
        voice_.level_step = 0;
        playing_ = true;
        if (attributes_ & 0x80) forget(this);  // the caller lets go of it now
        add_source(this);
        return OK;
    }
    int play(int) override { return play(); }
    int play(unsigned int) override { return play(); }
    int stop() override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        playing_ = false;
        remove_source(this);
        return OK;
    }
    int release() override {
        set_loop_state(0);
        return OK;
    }
    int is_playing() override { return playing_; }

    void set_volume(int volume) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        volume_ = volume;
        set_sides();
    }
    void set_pan(int pan) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        pan_8_ = pan;
        set_sides();
    }
    int set_pitch(int cents) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        voice_.pitch = pow(2, cents / 1200.0);
        return OK;
    }
    int fade() override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        voice_.fade(0, fade_38_);
        return OK;
    }
    void fade(unsigned long time) override {
        set_fade(time);
        fade();
    }
    int fade_in() override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        voice_.level = 0;
        voice_.fade(1, fade_38_);
        return OK;
    }
    void ramp(int from, int to, unsigned int time) override {
        std::lock_guard<std::recursive_mutex> guard(mixer_lock);
        voice_.level = gain_of(from);
        voice_.fade(gain_of(to), time);
    }

    void set_loop_state(long loop) override { loop_flag_30_ = loop; }
    int is_looping() override { return loop_flag_30_ != 0; }
    int set_attrib(unsigned long attributes) override {
        attributes_ = attributes;
        if (attributes & 2) loop_flag_30_ = 1;
        return OK;
    }
    int get_attrib() override { return attributes_; }
    int get_ms_length() override { return voice_.sample ? voice_.sample->milliseconds() : 0; }
    int get_time() override { return voice_.sample ? (int)(voice_.position * 1000 / voice_.sample->rate) : 0; }
    int get_time(unsigned int) override { return get_time(); }

    void mix(float *out, int frames) override {
        if (!playing_) return;
        voice_.loop_end = loop_flag_30_ ? voice_.sample->frames : 0;
        playing_ = voice_.mix(out, frames);
    }

    static void forget(Sound *sound);

  private:
    void set_sides() {
        voice_.set_pan(pan_8_);
        voice_.left *= gain_of(volume_);
        voice_.right *= gain_of(volume_);
    }
    std::string name_;
    Voice voice_;
    unsigned attributes_ = 0;
    volatile bool playing_ = false;
};

class PlayingScore : public Midi {
  public:
    int load(const char *name) override { return score_.load(linux_path(name)) ? OK : NOT_FOUND; }
    int unload() override {
        score_.stop();
        PlayingWave::forget(this);
        return OK;
    }
    int is_loaded() override { return 0; }
    int play() override {
        score_.play();
        return OK;
    }
    int stop() override {
        score_.stop();
        return OK;
    }
    int is_playing() override { return score_.playing(); }
    void set_volume(int volume) override { score_.set_volume(volume); }
    int play_trackset(unsigned int id) override {
        score_.start_set(id);
        return OK;
    }
    int stop_trackset(unsigned int id) override {
        score_.stop_set(id);
        return OK;
    }
    int xpose_trackset(unsigned int id, int cents) override {
        score_.transpose_set(id, cents);
        return OK;
    }
    bool is_trackset_playing(unsigned int id) override { return score_.set_playing(id); }
    int set_track_loop_state(int track, int loop) override {
        score_.set_track_loop(track, loop & 0xFF);
        return OK;
    }

  private:
    Score score_;
};

// Sounds that the game let go of while they may still play. They are deleted when they are silent.
static std::list<Sound *> forgotten;

void PlayingWave::forget(Sound *sound) {
    if (std::find(forgotten.begin(), forgotten.end(), sound) == forgotten.end()) forgotten.push_back(sound);
}

static int __cdecl create_sound(Sound **result, const char *name, int kind) {
    for (auto at = forgotten.begin(); at != forgotten.end();) {
        Sound *sound = *at;
        if (sound->is_playing()) {
            ++at;
        } else {
            at = forgotten.erase(at);
            delete sound;
        }
    }
    if (kind == 1) *result = new PlayingWave(name);
    else if (kind == 2 || kind == 5) *result = new PlayingScore;
    else return UNSUPPORTED;  // talking to each other in network games
    return OK;
}

static int __cdecl delete_sound(void *sound) {
    forgotten.remove((Sound *)sound);
    delete (Sound *)sound;
    return OK;
}

static int __cdecl init_timer(unsigned long, unsigned long) { return OK; }
static int __cdecl release_all() {
    mixer_paused = true;
    return OK;
}

class Speakers : public Wave_Device {
  public:
    int init(void *, unsigned long) override {
        if (!open_mixer()) return NO_DEVICE;
        mixer_paused = false;
        return OK;
    }
    int release() override { return OK; }
    void set_volume(unsigned int volume) override {
        volume_8_ = volume;
        mixer_volume = gain_of(volume);
    }
    int get_volume() override { return volume_8_; }
    void suspend() override { mixer_paused = true; }
    void restart() override { mixer_paused = false; }
    int disable() override {
        disabled_ = 1;
        return OK;
    }
    int enable() override {
        disabled_ = 0;
        return OK;
    }
    int is_disabled() override { return disabled_; }
    IDirectSound *get_ds() override {
        IDirectSound *result = NULL;
        DirectSoundCreate(NULL, &result, NULL);
        return result;
    }

  private:
    int disabled_ = 0;
};

class ScorePlayer : public Midi_Device {
  public:
    int init(void *, unsigned long) override { return OK; }
    int release() override { return OK; }
};

static int __cdecl create_speakers(SoundDeviceBase **result, unsigned long) {
    static Speakers *speakers = new Speakers;
    *result = speakers;
    return OK;
}
static int __cdecl create_score_player(SoundDeviceBase **result, unsigned long) {
    static ScorePlayer *player = new ScorePlayer;
    *result = player;
    return OK;
}
static int __cdecl no_microphone(SoundDeviceBase **, unsigned long) { return UNSUPPORTED; }
static int __cdecl nothing_to_delete() { return OK; }
static unsigned int __cdecl version() { return SoundHeaderVersion << 8; }

static const SoundDllEntries entries = {create_sound, delete_sound, init_timer, release_all,
                                        create_speakers, nothing_to_delete, create_score_player, nothing_to_delete,
                                        no_microphone, nothing_to_delete, version};

HMODULE WINAPI LoadLibraryA(LPCSTR name) { return strcasestr(name, "soundx") ? (HMODULE)&entries : NULL; }
FARPROC WINAPI GetProcAddress(HMODULE module, LPCSTR name) {
    const DWORD number = (DWORD)name;  // the game asks by number, from 1
    if (module != (HMODULE)&entries || number < 1 || number > 11) return NULL;
    return ((FARPROC *)&entries)[number - 1];
}
BOOL WINAPI FreeLibrary(HMODULE) { return TRUE; }
