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
#include <stdlib.h>

 /*
  * Heap class: Handles managing or allocating memory.
  */
class Heap {
  friend struct TexHeap;
 public:
  // OUT OF LINE, and that is what `Strings` needs: its own constructor
  // opens `push esi; mov esi, ecx; call ?0Heap`, a real call to the base.
  // Defined in-class the compiler inlines it and the caller never matches.
  Heap();   // 005D4560
  // Provisional name for zeroing at 0x005D4540; not a second C++ constructor.
  // It leaves EAX zero, unlike 0x005D4560's returned receiver. Caller and
  // lifecycle role remain unknown; similar field stores alone do not prove them.
  void Heap2();
  // OUT OF LINE, like the constructor above - and for the same reason plus
  // one: an in-class destructor is EXPANDED at every implicit base/member
  // teardown site, so `~Strings` and `~TextIndex` open-code nineteen
  // instructions (and, in TextIndex's case, an SEH unwind frame) where the
  // image's own are a five-byte `jmp` and a four-instruction tail. Defined
  // in heap.cpp each site emits the one call the image makes.
  ~Heap();  // 005D45B0: ordinary base/member teardown

  // Dialog::close calls the cleanup body at 005D4580 while retaining its
  // embedded Heap for later initialization. shutdown does not end its
  // lifetime (Mac traceback name; this tree called it reset).
  void shutdown();
  void squeeze(int UNUSED(toggle) toggle);
    BOOL init(int req_size);
  LPVOID get(int req_size);
  // additional functions to assist with encapsulation
  size_t get_base_size() { return base_size_; } // Get base total memory size
  LPVOID get_base() { return base_; }   // Get base memory address pointer
  LPVOID get_current() { return current_; } // Get next free memory address pointer
  int get_free_size() { return free_size_; } // Get size of the free memory

 private:
  signed char err_flags_; // (+0) -> error toggle
  LPVOID base_;      // (+4) -> pointer to base memory address
  LPVOID current_;   // (+8) -> current memory address position
  size_t base_size_; // (+12) -> size of total memory
  int free_size_; // (+16) -> size of free available memory
};

