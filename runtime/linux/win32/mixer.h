// Everything that can be heard. Knows nothing of Windows or of the game.
#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <vector>

const int MIXER_RATE = 44100;

namespace win32 {

struct Sample {
    std::vector<float> data;  // for each frame one number per channel
    int channels = 1;
    int rate = 22050;
    size_t frames = 0;
    int note = 60;  // the key at which it sounds as recorded
    size_t loop_start = 0, loop_end = 0;  // nothing repeats if they are equal
    int milliseconds() const { return (int)(frames * 1000.0 / rate); }
};

// One playing sample. Adds itself to `out`, two numbers per frame, and says whether it goes on.
struct Voice {
    std::shared_ptr<Sample> sample;
    double position = 0;
    double pitch = 1;
    float left = 1, right = 1;
    float level = 1, level_step = 0, level_end = 1;  // a fade; the voice ends when it reaches 0
    size_t loop_start = 0, loop_end = 0;

    void set_pan(int pan);  // -64 to 63
    void fade(float to, unsigned milliseconds);
    bool mix(float *out, int frames);
};

struct Source {
    bool film = false;  // is heard while the rest pauses
    virtual ~Source() {}
    virtual void mix(float *out, int frames) = 0;  // with mixer_lock held
};

}  // namespace win32
using namespace win32;

// A WAV or MP3 file. NULL if it is neither. Files in use are kept once.
std::shared_ptr<Sample> load_sample(const std::string &path);

extern std::recursive_mutex mixer_lock;
extern float mixer_volume;  // of all but films
extern bool mixer_paused;   // all but films
bool open_mixer();          // false without a sound device
void add_source(Source *source);
void remove_source(Source *source);
