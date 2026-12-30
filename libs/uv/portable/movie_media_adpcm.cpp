// MOVIE_MEDIA_ADPCM.ASM in C++ - uV's IMA ADPCM decoders for one and two channels.
#include "stdafx.h"
#include "movie_media.h"

// IMA ADPCM has 89 step sizes and a signed four-bit sample code.
// Shift each contribution separately to preserve the decoder's rounding.
#define DELTA(step, code) \
    (((code) & 8 ? -1 : 1) * (((step) >> 3) + ((code) & 1 ? (step) >> 2 : 0) + ((code) & 2 ? (step) >> 1 : 0) \
                              + ((code) & 4 ? (step) : 0)))
#define ROW(step) \
    DELTA(step, 0), DELTA(step, 1), DELTA(step, 2), DELTA(step, 3), DELTA(step, 4), DELTA(step, 5), \
    DELTA(step, 6), DELTA(step, 7), DELTA(step, 8), DELTA(step, 9), DELTA(step, 10), DELTA(step, 11), \
    DELTA(step, 12), DELTA(step, 13), DELTA(step, 14), DELTA(step, 15)
#define DELTAS \
    ROW(7), ROW(8), ROW(9), ROW(10), ROW(11), ROW(12), ROW(13), ROW(14), ROW(16), ROW(17), \
    ROW(19), ROW(21), ROW(23), ROW(25), ROW(28), ROW(31), ROW(34), ROW(37), ROW(41), ROW(45), \
    ROW(50), ROW(55), ROW(60), ROW(66), ROW(73), ROW(80), ROW(88), ROW(97), ROW(107), ROW(118), \
    ROW(130), ROW(143), ROW(157), ROW(173), ROW(190), ROW(209), ROW(230), ROW(253), ROW(279), ROW(307), \
    ROW(337), ROW(371), ROW(408), ROW(449), ROW(494), ROW(544), ROW(598), ROW(658), ROW(724), ROW(796), \
    ROW(876), ROW(963), ROW(1060), ROW(1166), ROW(1282), ROW(1411), ROW(1552), ROW(1707), ROW(1878), ROW(2066), \
    ROW(2272), ROW(2499), ROW(2749), ROW(3024), ROW(3327), ROW(3660), ROW(4026), ROW(4428), ROW(4871), ROW(5358), \
    ROW(5894), ROW(6484), ROW(7132), ROW(7845), ROW(8630), ROW(9493), ROW(10442), ROW(11487), ROW(12635), ROW(13899), \
    ROW(15289), ROW(16818), ROW(18500), ROW(20350), ROW(22385), ROW(24623), ROW(27086), ROW(29794), ROW(32767)

// Both releases retain a copy with byte adjustments just before the
// coefficient table. No direct reference to this first copy is known.
extern "C" {
extern int media_adpcm_deltas[89 * 16];
int media_adpcm_deltas[89 * 16] = {DELTAS};
extern signed char media_adpcm_index_adjust[8];
signed char media_adpcm_index_adjust[8] = {-1, -1, -1, -1, 2, 4, 6, 8};
}

// C++ coefficient lookups at offsets 0 and 16 extend into the first
// delta row. The decoders keep the step index in bytes: 64 for each step.
MediaAdpcmStorage MediaAdpcmTables = {
    {0, 240, 460, 392, 0, 0, -208, -220, DELTAS},
    {-64, -64, -64, -64, 128, 256, 384, 512},
    0, 0, 0, 0,
};

#define adpcm_adjust MediaAdpcmTables.index_adjust
#define predictor_left MediaAdpcmTables.predictor_left
#define predictor_right MediaAdpcmTables.predictor_right
#define step_index_left MediaAdpcmTables.step_index_left
#define step_index_right MediaAdpcmTables.step_index_right

static inline int adpcm_delta(int step_index, unsigned int code) {
    return *(const int *)((const BYTE *)(MediaAdpcmTables.lookup_and_delta_words + 8) + step_index + code * 4);
}

static inline int clamp_sample(int sample) {
    if (sample > 0x7fff) return 0x7fff;
    if (sample < -0x8000) return -0x8000;
    return sample;
}

static inline int clamp_step_index(int step_index) {
    if (step_index > 0x1600) return 0x1600;
    if (step_index < 0) return 0;
    return step_index;
}

// Decode the samples `first_sample` to `first_sample + sample_count`. The high half of a byte comes first: it is the
// even sample. The caller keeps the predictor and the step index from one block to the next.
void __cdecl media_decode_ima_mono(int first_sample, unsigned char *codes, short *samples, int sample_count,
                        int *predictor, int *step_index) {
    int sample = first_sample;
    const int end = sample_count + first_sample;
    int step = *step_index;
    int predicted = (short)*predictor;
    do {
        unsigned int code = *codes;
        if (sample & 1) {
            code &= 0xf;
            codes++;
        } else {
            code >>= 4;
        }
        predicted = clamp_sample(predicted + adpcm_delta(step, code));
        *samples++ = predicted;
        sample++;
        step = clamp_step_index(step + adpcm_adjust[code & 7]);
    } while (sample < end);
    *predictor = predicted;
    *step_index = step;
}

// The high half of each byte is the left channel. The caller keeps both channels in one word, the left one low.
void __cdecl media_decode_ima_stereo(unsigned char *codes, short *samples, int count,
                        int *predictors, int *step_indices) {
    step_index_left = (short)*step_indices;
    step_index_right = *step_indices >> 16;
    predictor_left = (short)*predictors;
    predictor_right = *predictors >> 16;
    int pair = 0;
    do {
        unsigned int code = *codes >> 4;
        int step = step_index_left;
        int predicted = clamp_sample(predictor_left + adpcm_delta(step, code));
        samples[pair * 2] = predicted;
        predictor_left = predicted;
        step_index_left = clamp_step_index(step + adpcm_adjust[code & 7]);

        code = *codes & 0xf;
        step = step_index_right;
        predicted = clamp_sample(predictor_right + adpcm_delta(step, code));
        samples[pair * 2 + 1] = predicted;
        predictor_right = predicted;
        step_index_right = clamp_step_index(step + adpcm_adjust[code & 7]);
        pair++;
        codes++;
    } while (pair < count);
    *predictors = predictor_right << 16 | (predictor_left & 0xffff);
    *step_indices = step_index_right << 16 | (step_index_left & 0xffff);
}
