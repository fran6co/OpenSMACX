#include "score.h"

#include <SDL3/SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <map>

std::string linux_path(const char *path);  // files.cpp

// Program flags
enum { RANDOM_PITCH = 1, ENDS_WITH_KEY = 8, FIXED_PITCH = 0x10 };

typedef std::vector<unsigned char> Bytes;

static int number(const Bytes &file, size_t at) {
    int value = 0;
    if (at + 4 <= file.size()) memcpy(&value, &file[at], 4);
    return value;
}

static std::string text(const Bytes &file, size_t *at, size_t end) {
    std::string result;
    while (*at < end && file[*at]) result += file[(*at)++];
    ++*at;
    return result;
}

static unsigned big_endian(const Bytes &file, size_t at, int bytes) {
    unsigned value = 0;
    while (bytes--) value = value << 8 | file[at++];
    return value;
}

static std::shared_ptr<Sample> sample_named(const std::string &name) {
    return load_sample(linux_path(name.c_str()));  // the scores name some that the game does not have
}

bool Score::load(const std::string &path) {
    size_t length;
    void *bytes = SDL_LoadFile(path.c_str(), &length);
    if (bytes == NULL) return false;
    const Bytes file((unsigned char *)bytes, (unsigned char *)bytes + length);
    SDL_free(bytes);

    struct TrackSetting {
        int track, flags, velocity;
    };
    struct KeyMap {
        std::vector<Range> ranges;
        int release;
    };
    std::vector<TrackSetting> settings;
    std::map<std::string, KeyMap> maps;
    std::map<int, std::string> wanted;
    size_t at = 0;
    while (at + 8 <= file.size() && memcmp(&file[at], "MThd", 4) != 0) {
        const size_t body = at + 8;
        const size_t end = std::min(file.size(), body + (unsigned)number(file, at + 4));
        const std::string tag((const char *)&file[at], 4);
        size_t place = body;
        if (tag == "prgm") {
            const int id = number(file, body);
            if (id < 0 || id > 127) return false;
            Program &program = programs_[id];
            program.flags = number(file, body + 4);
            program.cents_high = number(file, body + 8);
            program.cents_low = number(file, body + 12);
            program.release = number(file, body + 24);
            // Either a sample for all keys, or a name and the name of its key map.
            place = body + 28;
            const std::string name = text(file, &place, end);
            if (place < end) wanted[id] = text(file, &place, end);
            else program.ranges.push_back({0, 127, sample_named(name), 1});
        } else if (tag == "kmap") {
            place = body + 12;
            KeyMap &map = maps[text(file, &place, end)];
            const int count = number(file, place);
            place += 8;
            for (int i = 0; i < count && place + 12 < end; ++i) {
                const int high = number(file, place), low = number(file, place + 4);
                const int voices = number(file, place + 8);
                place += 12;
                map.ranges.push_back({low, high, sample_named(text(file, &place, end)), voices});
            }
            map.release = place + 4 <= end ? number(file, place) : 250;
        } else if (tag == "trak") {
            settings.push_back({number(file, body), number(file, body + 4), number(file, body + 8)});
        } else if (tag == "glbl") {
            const int size = number(file, body + 4), count = number(file, body + 8);
            place = body + 4 + number(file, body);
            for (int i = 0; i < count && size >= 32 && place + size <= end; ++i, place += size) {
                const int kind = number(file, place);
                sets_.push_back({number(file, place + 4), number(file, place + 8), number(file, place + 12),
                                 number(file, place + 28), size >= 36 ? number(file, place + 32) : -1,
                                 (kind & 4) != 0, (kind & 1) != 0});
            }
        }
        at = end;
    }
    for (const auto &want : wanted) {
        const auto map = maps.find(want.second);
        if (map == maps.end()) continue;
        programs_[want.first].ranges = map->second.ranges;
        programs_[want.first].release = map->second.release;
    }
    if (!read_midi(file, at)) return false;
    for (const TrackSetting &setting : settings) {
        if (setting.track < 0 || setting.track >= (int)tracks_.size()) continue;
        tracks_[setting.track].loop = (setting.flags & 2) != 0;
        tracks_[setting.track].velocity = setting.velocity;
    }
    return true;
}

bool Score::read_midi(const Bytes &file, size_t at) {
    if (at + 14 > file.size()) return false;
    division_ = big_endian(file, at + 12, 2);
    at += 14;
    while (at + 8 <= file.size()) {
        const size_t end = std::min(file.size(), at + 8 + big_endian(file, at + 4, 4));
        at += 8;
        auto quantity = [&] {
            unsigned value = 0;
            while (at < end) {
                value = value << 7 | (file[at] & 0x7F);
                if (!(file[at++] & 0x80)) break;
            }
            return value;
        };
        Track track;
        unsigned tick = 0;
        unsigned char status = 0;
        while (at < end) {
            tick += quantity();
            if (at < end && file[at] & 0x80) status = file[at++];
            if (at >= end || status < 0x80) break;
            if (status >= 0xF0) {
                const unsigned char kind = status == 0xFF ? file[at++] : 0;
                const unsigned size = quantity();
                if (kind == 0x51 && at + 3 <= end)
                    track.events.push_back({tick, status, 0, 0, (int)big_endian(file, at, 3)});
                at += size;
                if (kind == 0x2F) break;
            } else {
                const bool one = (status & 0xE0) == 0xC0;
                if (at + (one ? 1 : 2) > end) break;
                track.events.push_back({tick, status, file[at], one ? (unsigned char)0 : file[at + 1], 0});
                at += one ? 1 : 2;
            }
        }
        track.length = tick;
        tracks_.push_back(track);
        at = end;
    }
    return !tracks_.empty();
}

void Score::play() {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    if (playing_) return;
    now_ = 0;
    for (Track &track : tracks_) {
        track.next = 0;
        track.start = 0;
    }
    tracks_[0].active = true;  // has the tempo
    playing_ = true;
    add_source(this);
}

void Score::stop() {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    playing_ = false;
    for (Track &track : tracks_) track.active = false;
    notes_.clear();
    remove_source(this);
}

void Score::set_volume(int volume) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    volume_ = std::max(0, std::min(127, volume));
    for (Note &note : notes_) set_level(&note);
}

Score::Set *Score::find(int id) {
    for (Set &set : sets_) {
        if (set.id == id && set.first >= 0 && set.first <= set.last && set.last < (int)tracks_.size()) return &set;
    }
    return NULL;
}

void Score::start_set(int id) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    const Set *set = find(id);
    if (set == NULL) return;
    stop_set(id);
    if (set->tempo > 0) tempo_ = set->tempo;
    for (int i = set->first; i <= set->last; ++i) {
        Track &track = tracks_[i];
        track.next = 0;
        track.active = true;
        track.start = now_;
        if (!playing_) continue;
        // A set waits for the next bar, or for the next round of a track, so that all stay in time.
        const int bar = 4 * division_;
        const int leader = set->follows > 0 && set->follows < (int)tracks_.size() ? set->follows : i;
        const int round = tracks_[leader].length;
        if (set->on_loop && round > 0) track.start = (floor(now_ / round) + 1) * round;
        else if (set->on_bar) track.start = (floor(now_ / bar) + 1) * bar;
    }
}

void Score::stop_track(int track) {
    tracks_[track].active = false;
    for (int key = 0; key < 128; ++key) stop_note(track, key);
}

void Score::stop_set(int id) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    const Set *set = find(id);
    if (set == NULL) return;
    for (int i = set->first; i <= set->last; ++i) stop_track(i);
}

void Score::transpose_set(int id, int cents) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    const Set *set = find(id);
    if (set == NULL) return;
    for (int i = set->first; i <= set->last; ++i) tracks_[i].cents = cents;
}

bool Score::set_playing(int id) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    const Set *set = playing_ ? find(id) : NULL;
    if (set == NULL) return false;
    for (int i = set->first; i <= set->last; ++i) {
        if (tracks_[i].active) return true;
    }
    return false;
}

void Score::set_track_loop(int track, bool loop) {
    std::lock_guard<std::recursive_mutex> guard(mixer_lock);
    if (track >= 0 && track < (int)tracks_.size()) tracks_[track].loop = loop;
}

void Score::set_level(Note *note) {
    const Channel &channel = channels_[note->channel];
    const float gain = std::max(0, note->velocity) / 127.0f * channel.volume / 127.0f * volume_ / 127.0f;
    note->voice.set_pan(channel.pan - 63);
    note->voice.left *= gain;
    note->voice.right *= gain;
}

void Score::start_note(int track, int channel, int key, int velocity) {
    const Program &program = programs_[channels_[channel].program];
    const Range *range = NULL;
    for (const Range &candidate : program.ranges) {
        if (candidate.low <= key && key <= candidate.high) range = &candidate;
    }
    if (range == NULL || range->sample == NULL || notes_.size() >= 96) return;
    const bool held = program.flags & ENDS_WITH_KEY;
    for (const Note &note : notes_) {
        if (held && note.held && note.track == track && note.key == key) return;
    }
    // The original kept samples up to 128 KB in memory and played them up to 16 times at once. It read longer ones
    // from the disk while they played, and had only as many copies of them as the score asks for. A note that finds
    // no free one is not played.
    const Sample &sample = *range->sample;
    const size_t frames = sample.loop_end > sample.loop_start ? sample.loop_end - sample.loop_start : sample.frames;
    const int most = frames * sample.channels * 2 > 0x20000 ? std::max(1, range->voices) : 16;
    int sounding = 0;
    for (const Note &other : notes_) sounding += other.voice.sample == range->sample;
    if (sounding >= most) return;
    Note note;
    note.track = track;
    note.channel = channel;
    note.key = key;
    note.velocity = velocity + tracks_[track].velocity;
    note.held = held;
    note.release = program.release;
    note.voice.sample = range->sample;
    int cents = 0;
    if (!(program.flags & FIXED_PITCH)) cents = (key - range->sample->note) * 100 + tracks_[track].cents;
    if (program.flags & RANDOM_PITCH) {
        const int span = program.cents_high - program.cents_low + 1;
        if (span > 0) cents += program.cents_low + rand() % span;
    }
    note.voice.pitch = pow(2, cents / 1200.0);
    if (held) {
        note.voice.loop_start = range->sample->loop_start;
        note.voice.loop_end = range->sample->loop_end;
    }
    set_level(&note);
    notes_.push_back(note);
}

void Score::stop_note(int track, int key) {
    for (Note &note : notes_) {
        if (!note.held || note.track != track || note.key != key) continue;
        note.held = false;
        note.voice.fade(0, note.release);
    }
}

void Score::handle(int track, const Event &event) {
    Channel &channel = channels_[event.status & 15];
    switch (event.status >> 4) {
    case 8: stop_note(track, event.first); break;
    case 9:
        if (event.second) start_note(track, event.status & 15, event.first, event.second);
        else stop_note(track, event.first);
        break;
    case 11:
        if (event.first == 10) channel.pan = event.second;
        if (event.first == 7) {
            channel.volume = event.second;
            for (Note &note : notes_) {
                if (note.track == track && note.channel == (event.status & 15)) set_level(&note);
            }
        }
        break;
    case 12: channel.program = event.first & 0x7F; break;
    case 15:
        if (event.tempo > 0) tempo_ = 60000000.0 / event.tempo;
        break;
    }
}

void Score::mix(float *out, int frames) {
    while (frames > 0) {
        const int part = std::min(frames, 64);
        for (size_t i = 0; i < tracks_.size(); ++i) {
            Track &track = tracks_[i];
            while (track.active) {
                if (track.next < track.events.size()) {
                    if (track.start + track.events[track.next].tick > now_) break;
                    handle(i, track.events[track.next++]);
                } else {
                    if (track.start + track.length > now_) break;
                    if (track.loop && track.length > 0) {
                        track.next = 0;
                        track.start += track.length;
                    } else {
                        stop_track(i);
                    }
                }
            }
        }
        for (size_t i = 0; i < notes_.size();) {
            if (notes_[i].voice.mix(out, part)) {
                ++i;
            } else {
                notes_[i] = notes_.back();
                notes_.pop_back();
            }
        }
        now_ += part * tempo_ / 60 * division_ / MIXER_RATE;
        out += 2 * part;
        frames -= part;
    }
}
