#pragma once

#include "stringstruct.h"

// In the image all twelve local StringList constructions call the shared
// ClassList constructor. Owners of embedded lists expand it instead. Keep
// its definition available to those owners and the explicit instantiations.
// The Mac constructor at 0xBCF08 clears the five fields in this order.
template <class T>
ClassList<T>::ClassList() {
  head_ = 0;
  current_ = 0;
  entry_count_ = 0;
  current_position_ = 0;
  allocator_ = 0;
}
