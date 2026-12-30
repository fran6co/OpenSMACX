// The inverse DCT that every pass in MOVIE_MEDIA_IDCT.ASM and MOVIE_MEDIA_DECODER_UV.ASM repeats.
#pragma once

#include <string.h>

// The constants, in the order of both tables: round(2^31 / sqrt(2)), three factors and 1.5 * 2^52.
struct MediaIdctConstants {
    int half_root;
    float factor_a, factor_b, factor_c;
    float round_bias;
};

// The bias leaves the rounded number in the low half of the double.
static inline int idct_round(double value, float round_bias) {
    const double biased = value + round_bias;
    int rounded[2];
    memcpy(rounded, &biased, 8);
    return rounded[0];
}

static inline int multiply_high(int a, int b) {
    return (int)((long long)a * b >> 32);
}

static inline void media_idct_butterfly(const int *in, int *out, const MediaIdctConstants &constants) {
    const int sum_53 = in[5] + in[3], difference_53 = in[5] - in[3];
    const int sum_17 = in[1] + in[7], difference_17 = in[1] - in[7];
    const int odd_sum = sum_17 + sum_53;
    const double turned = ((double)difference_17 + difference_53) * constants.factor_c;
    const int low = idct_round(difference_53 * (double)constants.factor_a + turned, constants.round_bias);
    const int high = idct_round(difference_17 * (double)constants.factor_b - turned, constants.round_bias);
    const int odd = multiply_high(sum_17 - sum_53, constants.half_root) * 2;
    const int odd_2 = low + odd, odd_1 = odd + high, odd_0 = high + odd_sum;

    const int scaled_26 = multiply_high(in[2] - in[6], constants.half_root) * 2;
    const int sum_26 = in[2] + in[6] + scaled_26;
    const int sum_04 = in[0] + in[4], difference_04 = in[0] - in[4];
    const int even_1 = difference_04 + scaled_26, even_2 = difference_04 - scaled_26;
    const int even_0 = sum_04 + sum_26, even_3 = sum_04 - sum_26;
    out[2] = odd_2 + even_2;
    out[5] = even_2 - odd_2;
    out[3] = low + even_3;
    out[4] = even_3 - low;
    out[0] = odd_0 + even_0;
    out[1] = even_1 + odd_1;
    out[6] = even_1 - odd_1;
    out[7] = even_0 - odd_0;
}

// The first pass turns the rows of the block into columns, nine words apart.
static inline void media_idct_columns(const int *in, int *out, const MediaIdctConstants &constants) {
    if ((in[1] | in[2] | in[3] | in[4] | in[5] | in[6] | in[7]) == 0) {
        const int value = in[0];
        for (int k = 0; k < 8; k++) out[k * 9] = value;
        return;
    }
    int column[8];
    media_idct_butterfly(in, column, constants);
    for (int k = 0; k < 8; k++) out[k * 9] = column[k];
}
