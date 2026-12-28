#pragma once


// One 16-byte record shared by the original static table owner and the
// frame-initialization consumer. Fields are named only where the decoder
// reads them; the remaining word stays explicitly unresolved.
struct MediaDecoderCodebookRecord {
  unsigned int word_before_cursor;
  unsigned int word_at_cursor;
  unsigned int unresolved_word_4;
  unsigned int selector_word_at_plus8;
};
