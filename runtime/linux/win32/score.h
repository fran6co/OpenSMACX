// The game's music: .amb files. Each has programs (instruments) made of samples, a table of track
// sets, and a MIDI file. The game starts, stops and transposes the sets as the play goes on.
#pragma once

#include "mixer.h"

namespace win32 {

class Score : public Source {
  public:
    ~Score() { remove_source(this); }
    bool load(const std::string &path);
    void play();
    void stop();
    bool playing() const { return playing_; }
    void set_volume(int volume);  // 0 to 127
    void start_set(int id);
    void stop_set(int id);
    void transpose_set(int id, int cents);
    bool set_playing(int id);
    void set_track_loop(int track, bool loop);
    void mix(float *out, int frames) override;

  private:
    struct Range {
        int low, high;
        std::shared_ptr<Sample> sample;
        int voices;  // how often a long sample may sound at once
    };
    struct Program {
        int flags = 0;
        int cents_high = 0, cents_low = 0;
        int release = 250;  // milliseconds
        std::vector<Range> ranges;
    };
    struct Event {
        unsigned tick;
        unsigned char status, first, second;
        int tempo;
    };
    struct Track {
        std::vector<Event> events;
        unsigned length = 0;
        size_t next = 0;
        double start = 0;
        bool active = false, loop = false;
        int velocity = 0;  // added to that of each note
        int cents = 0;
    };
    struct Set {
        int id, first, last, tempo, follows;
        bool on_bar, on_loop;
    };
    struct Channel {
        int volume = 127, program = 0, pan = 63;
    };
    struct Note {
        Voice voice;
        int track, channel, key, velocity;
        bool held;
        int release;
    };

    bool read_midi(const std::vector<unsigned char> &file, size_t at);
    Set *find(int id);
    void stop_track(int track);
    void handle(int track, const Event &event);
    void start_note(int track, int channel, int key, int velocity);
    void stop_note(int track, int key);
    void set_level(Note *note);

    std::vector<Track> tracks_;
    std::vector<Set> sets_;
    std::vector<Program> programs_ = std::vector<Program>(128);
    Channel channels_[16];
    std::vector<Note> notes_;
    unsigned division_ = 120;
    double tempo_ = 120, now_ = 0;  // `now_` in ticks
    int volume_ = 127;
    bool playing_ = false;
};

}  // namespace win32
using namespace win32;
