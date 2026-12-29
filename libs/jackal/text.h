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

#include "general.h"
#include "strings.h"

// Shared by Text::open and both TextIndex filename operations.
extern char TextFileExtension[];

static const int TextLineBufferSize = 512;
static const int TextLineReadLimit = TextLineBufferSize - 1;
static const int TextFileNameSize = 80;
static const int TextFilePathSize = 256;

 /*
  * Text class: Handles basic text operations.
  */
// `mem_get` is general.h's, declared here because the constructor below is
// defined in-class and calls it. Spelled identically to general.h's line, or
// VC6 reports `C2373: redefinition; different type modifiers` on whichever
// declaration it sees second.
LPVOID __cdecl mem_get(int size);

class Text {
 public:
  Text(); // 005FD860
  // Startup at 0x005FD400 expands this constructor in text.cpp. StringList
  // calls the standalone copy emitted after the default constructor.
  // `int`, NOT `size_t`. The image's own name for it is `??0Text@@QAE@H@Z`
  // and `H` is `int`; 0x005FD880 is BYTE_EXACT against a body taking one.
  Text(int size);  // 005FD880
  // `??__FTxt` at
  // 0x005FD460 - the atexit thunk the compiler pairs with `??__ETxt` - runs
  // the destructor INLINE, doing the fclose and the frees itself with no
  // `call ??1Text@@QAE@XZ` anywhere in it.
  ~Text() { shutdown(); }   // 00608C00

  int init(size_t size);
  void shutdown();
  void close();
  BOOL open(LPCSTR src_id, LPCSTR section_id);
  LPSTR get();
  LPSTR string();
  LPSTR item();
  LPSTR item_string();
  int item_number();
  int item_binary();
  int item_hex();
  // additional functions to assist with encapsulation
  LPSTR update() { current_pos_ = buffer_get_; return buffer_get_; }
  LPSTR get_file_path() { return file_path_; }
  LPSTR get_buffer_item() { return buffer_item_; }
  LPSTR get_buffer_get() { return buffer_get_; }

  // The text reader's global aliases take the addresses of the file name
  // and cursor directly during static initialization.
  char file_name_[TextFileNameSize];  // (+0)    : stores text filename string
  char file_path_[TextFilePathSize]; // (+0x50) : stores path of last opened file
  LPSTR current_pos_;   // (+0x150)

 private:
  FILE *text_file_;     // (+0x154)
  LPSTR buffer_get_;    // (+0x158)
  LPSTR buffer_item_;   // (+0x15C)
};

// global
// `*const`, so VC6 can prove the placement in `??__ETxt` is not null.
// Through a plain `Text *` the placement `new (SharedTextReader) Text(512)` there emits a
// `cmp`/`je` guard the image does not have - 98 bytes against 86 - because
// the pointer is a variable it cannot fold. Nothing assigns to it.
// THE OBJECT, at 0x009B7BA0 in the shipped image.
//
// It was `Text *const Txt = (Text *)0x009B7BA0` - the injected-DLL spelling,
// naming storage inside a process this is no longer part of. That address is
// mapped in terranx.exe and in nothing this tree builds, so every `Txt->` in
// the recovered executable faults, and the program cannot reach its first
// line of text. A recovery that cannot run is not the goal.
//
// `Text SharedTextReader(512);` in text.cpp is what the image has, and declaring it is
// what produces BOTH catalogued initialisers: MSVC emits the constructor
// call and the `atexit` registration for any namespace-scope object with a
// non-trivial constructor and destructor. `??__ETxt` (0x005FD400) and
// `??__FTxt` (0x005FD460) are that pair. They are annotated on the
// definition itself, because there is no other source line they come from.
//
// Measurement uses explicit current emitted-symbol facts on the object in
// text.cpp. VC6 registers its startup root through `.CRT$XCU` and its shutdown
// through `atexit`; identify that graph and its accesses to SharedTextReader, not a guessed
// `_$E<n>` counter. Counters can change after TU edits. Compiler profiles may
// inline the operations or emit separate constructor/registration helpers;
// measuring the startup root does not grant its helpers the original span.
// The `??__E`/`??__F` names retain the original catalogue identities. The hand-written
// stand-ins that used to sit in text.cpp could be scored - one reached 97.8%
// - and were deleted with this change, because a hand-written copy of a
// function the compiler emits anyway is two definitions of one thing.
extern Text SharedTextReader;
// AN OBJECT, not a pointer to 0x009B7D00. That address is above the end
// of stored `.data` (0x006A8000), so it is zero-fill and the pointer form
// carried no information the object form does not - it only cost a load
// at each of its 26 uses, and dangles in an executable that is not the
// shipped image. text.cpp initializes both pointer globals directly from
// SharedTextReader's fields; their generated CRT callbacks follow SharedTextReader construction in the
// pinned initialization table, so no callable setter is needed.
extern LPSTR TextBufferGetPtr;
extern LPSTR TextBufferItemPtr;
void __cdecl text_close();
BOOL __cdecl text_open(LPCSTR src_id, LPCSTR section_id);
LPSTR __cdecl text_get();
LPSTR __cdecl text_string();
LPSTR __cdecl text_item();
LPSTR __cdecl text_item_string();
int __cdecl text_item_number();
int __cdecl text_item_binary();
int __cdecl text_item_hex();
