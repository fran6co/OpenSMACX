/*
 * Bounded word-state operation views for three original receiver-shaped
 * leaves. These distinct source types name only the word ranges touched by
 * their methods; they do not assert original class identity, complete object
 * extent, a relationship between the types, producer, caller, or lifetime.
 */
#pragma once


struct PrefixFlagState {
    unsigned int word_00_;
    unsigned int word_04_;
    unsigned int word_08_;

    PrefixFlagState *initialize();
};

struct NineWordSentinelState {
    unsigned int word_00_;
    unsigned int word_04_;
    unsigned int word_08_;
    unsigned int word_0C_;
    unsigned int word_10_;
    unsigned int word_14_;
    unsigned int word_18_;
    unsigned int word_1C_;
    unsigned int word_20_;

    NineWordSentinelState *reset();
};

struct PairWordState {
    unsigned int word_00_;
    unsigned int word_04_;
    unsigned int word_08_;

    PairWordState *reset_tail();
};
