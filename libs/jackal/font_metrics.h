#pragma once
#include "font.h"

// Share the observed signed Font metric operation with clients whose pinned
// bodies contain it inline. This helper name is descriptive; its original
// spelling is unknown. The out-of-line Font::line_advance definition currently resides with
// Buffer string writing in buffer.cpp; its original member, header-COMDAT,
// or free-helper provider form remains unproved.
inline int font_line_advance(const Font &font) {
  const int adjustment = font.height_offset_;
  if (adjustment >= 0) {
    return static_cast<int>(static_cast<unsigned int>(font.pixel_height()) +
                            static_cast<unsigned int>(adjustment));
  }
  return font.line_height();
}
