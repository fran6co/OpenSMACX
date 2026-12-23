/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenSMACX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenSMACX. If not, see <http://www.gnu.org/licenses/>.
 */
#pragma once
#include <cstdlib>
#include <stdint.h>
#include "general.h"  // free_if_set

class Heap; // allocator borrowed by the list

// The Mac build identifies PointerList<P3Win>. In the Windows image the
// destructor at 0x005F86F0 and deleting destructor at 0x005F8770 are
// emitted by window.cpp, the first user of this header-only template.
//
// One node of a PointerList ring. The list allocates exactly 0x1C bytes raw
// (mem_get or Heap::get, no constructor); only the four fields below are
// observed. Keep the leading and trailing storage opaque and untouched.
// The Mac build allocates 0x24 bytes here, the same size its ClassList<T>
// entry has there (and 0x1C is LinkListEntry's size on Windows), with
// the same id/payload/next/previous offsets: possibly one shared entry type,
// not established.
struct PointerListEntry {
  uint32_t unknown_00_;
  int id;                      // 0x04 - for PointerList<Win *>, the Win *
  void *payload;               // 0x08 - separately allocated sizeof(T) bytes
  PointerListEntry *next;      // 0x0C
  PointerListEntry *previous;  // 0x10
  uint8_t unknown_14_[8];
};

// THE LIST IS A TEMPLATE: PointerList<T>. The Mac Alien Crossfire build
// (CodeWarrior, every function named) carries PointerList<P3Win> - T is
// `Win *` - with ctor, dtor, num, pos, current_id, seek_id, seek_pos, close,
// add(int), remove(int), remove_all and next_id, and its Win holds one at
// +0xC8 exactly where ours does: Win::set_parent_dialog calls add(this) and
// seek_pos(0) on the dialog's +0xC8, remove_parent_dialog remove(this) on
// the parent's, and is_dialog_focus/show/key_*_event/pass_dialog_focus read
// num()/current_id(). Its constructor (0x27FA10) stores the vftable at +0
// and zeroes +4..+14 - the layout below. Its remove_all frees each node's
// payload and the node unless the allocator is set.
//
// The Windows image has no out-of-line copy of the members except the
// destructor (0x005F86F0) and its deleting twin (0x005F8770): every other
// member is expanded at its call sites. Its own one-slot vftable is
// 0x0066FF30. A circular doubly-linked ring: `head_` is the first node,
// `current_` the cursor whose +4 id `Win::is_dialog_focus` (0x005F2CA0)
// reads as the window holding focus. `allocator_` at +0x14 (Win+0xDC) is a
// Heap pointer: Win::init at 0x005EC493/0x005EC4A7 and set_parent_dialog at
// 0x005EC9A0 select Heap::get for 0x1C-byte nodes and 4-byte payloads when it
// is nonzero, retaining mem_get otherwise; the destructor skips individual
// frees when it is nonzero. No writer of a nonzero allocator is identified.
//
// NOT A SECOND BASE of Win: it is a plain member (`Win::list_`), so its
// vfptr is at Win+0xC8 and Win's genuine vfptr at offset zero is unchanged.
template <class T>
class PointerList {
 public:
  PointerList() : head_(0), current_(0), count_(0), tail_(0), allocator_(0) {}
  // DEFINED IN THE CLASS so VC6 can inline it into the deleting destructor
  // 0x005F8770: ONE function that restores the vfptr and walks the list.
  // Out of line, the deleting destructor tail-CALLS the complete destructor
  // and measures 14 instructions against the image's 54.
  virtual ~PointerList() { close(); }
  int close() {
      remove_all();
      tail_ = 0;
      return 0;
  }
  // IMAGE ORDER: a nonzero allocator_ skips the individual frees.
  void remove_all() {
      if (head_ != 0) {
          if (allocator_ == 0) {
              for (int i = 0; i < count_; ++i) {
                  current_ = head_->next;
                  free_if_set(head_->payload);
                  head_->payload = 0;
                  free_if_set(head_);
                  // The Mac copy (0x27FF14) stores this zero before the
                  // advance; VC6 drops it as a dead store.
                  head_ = 0;
                  head_ = current_;
              }
          }
          head_ = 0;
          tail_ = 0;
          count_ = 0;
      }
  }
  int num() { return count_; }
  int pos() { return tail_; }
  int current_id() { return head_ != 0 ? current_->id : 0; }
  // Rewinds the cursor to `pos`, counted backwards from the end when it is
  // negative. 0 when `pos` is out of range.
  int seek_pos(int pos) {
      if (pos > count_ - 1) {
          return 0;
      }
      current_ = head_;
      if (pos < 0) {
          if (abs(pos) > count_) {
              return 0;
          }
          for (int i = 0; i < abs(pos); ++i) {
              current_ = current_->previous;
          }
          pos = count_ + pos;
      } else {
          for (int i = 0; i < pos; ++i) {
              current_ = current_->next;
          }
      }
      tail_ = pos;
      return 1;
  }
  // Moves the cursor to the node carrying `id`: 1 when found.
  int seek_id(int id) {
      if (head_ == 0) {
          return 0;
      }
      tail_ = 0;
      current_ = head_;
      for (int i = 0; i < count_; ++i) {
          if (current_->id == id) {
              return 1;
          }
          tail_ = tail_ + 1;
          current_ = current_->next;
      }
      return 0;
  }
  // Advances the cursor around the ring and returns the new node's id.
  int next_id() {
      if (head_ == 0) {
          return 0;
      }
      current_ = current_->next;
      if (++tail_ == count_) {
          tail_ = 0;
      }
      return current_->id;
  }
  // Appends a node carrying `id` and a sizeof(T) payload; the cursor lands
  // on it. 4 when an allocation fails, leaving the partial state.
  int add(int id);
  // Unlinks and frees the first node carrying `id`; the cursor ends on the
  // last position.
  void remove(int id);

  PointerListEntry *head_;    // 0x4  (Win+0xCC)
  PointerListEntry *current_; // 0x8  (Win+0xD0)
  int count_;                 // 0xC  (Win+0xD4)
  // The cursor's index, pos(): the node walk does `++tail_ == count_`.
  int tail_;                  // 0x10 (Win+0xD8)
  Heap *allocator_;           // 0x14 (Win+0xDC)
};

template <class T>
int PointerList<T>::add(int id) {
    if (count_ == 0) {
        head_ = (allocator_ != 0)
            ? (PointerListEntry *)allocator_->get(sizeof(PointerListEntry))
            : (PointerListEntry *)mem_get(sizeof(PointerListEntry));
        if (head_ == 0) {
            return 4;
        }
        head_->id = id;
        head_->next = head_;
        head_->previous = head_;
        if (allocator_ != 0) {
            head_->payload = allocator_->get(sizeof(T));
        } else {
            head_->payload = mem_get(sizeof(T));
        }
        if (head_->payload == 0) {
            return 4;
        }
        current_ = head_;
    } else {
        head_->previous->next = (allocator_ != 0)
            ? (PointerListEntry *)allocator_->get(sizeof(PointerListEntry))
            : (PointerListEntry *)mem_get(sizeof(PointerListEntry));
        if (head_->previous->next == 0) {
            return 4;
        }
        head_->previous->next->previous = head_->previous;
        head_->previous->next->next = head_;
        head_->previous = head_->previous->next;
        current_ = head_->previous;
        current_->id = id;
        if (allocator_ != 0) {
            current_->payload = allocator_->get(sizeof(T));
        } else {
            current_->payload = mem_get(sizeof(T));
        }
        if (current_->payload == 0) {
            return 4;
        }
    }
    tail_ = count_;
    count_ = count_ + 1;
    return 0;
}

template <class T>
void PointerList<T>::remove(int id) {
    if (head_ == 0) {
        return;
    }
    for (int i = 0; i < count_; ++i) {
        if (current_->id == id) {
            current_->next->previous = current_->previous;
            current_->previous->next = current_->next;
            PointerListEntry *const node = current_;
            if (node == head_) {
                head_ = node->next;
            }
            current_ = current_->next;
            if (allocator_ == 0) {
                free_if_set(node->payload);
                node->payload = 0;
                free_if_set(node);
            }
            count_ = count_ - 1;
            break;
        }
        current_ = current_->next;
    }
    if (count_ == 0) {
        head_ = 0;
    }
    tail_ = count_ - 1;
}
