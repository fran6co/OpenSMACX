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
#include "buffer.h"
#include "palette.h"

/*
 * The FLIC on-disk structures the decoder family reads.
 *
 * FliHeader is the file header. Flic::init fetches all 0x80 bytes at a
 * stroke into Flic::header_ (0x00629E50), checks the magic, and every
 * wrap or rewind decision after that reads the two ring offsets. Only
 * the fields a body addresses are named; the rest stays padding.
 *
 * DataChunk is the 8-byte decoder prefix: a 4-byte size that counts the 6
 * on-disk header bytes themselves, a 2-byte type, and the word at +6 that
 * a type-0xF1FA frame ring uses as its subchunk count. The recursive decoder
 * also receives a six-byte subchunk read in an eight-byte stack slot; on
 * that path count_ is deliberately left untouched by fread.
 */
struct FliHeader {
    unsigned int size_;             // +0x00  size of the whole file
    unsigned short magic_;            // +0x04  0xAF12; Flic::init rejects the file otherwise
    unsigned short frames_;           // +0x06  frames in the animation ring
    unsigned short width_;            // +0x08
    unsigned short height_;           // +0x0A
    unsigned char reserved1_[4];      // +0x0C
    // RECOVERY_MEMBER: v1 FliHeader field_10_ 0x10 0x0043F2B0
    unsigned int field_10_;         // +0x10, DiploPop::start's timer interval
    unsigned char reserved1_tail_[0x3C]; // +0x14
    unsigned int first_frame_;      // +0x50  file offset of the first frame chunk
    unsigned int second_frame_;     // +0x54  file offset of the loop point
    unsigned char reserved2_[0x28];   // +0x58
};

struct DataChunk {
    unsigned int size_;             // +0x00  chunk size including the 6-byte header
    unsigned short type_;             // +0x04  0xF1FA frame ring, 7 delta, 0xD black,
                                //       0xF byte run, 0x10 copy
    unsigned short count_;            // +0x06  subchunk count when type_ is 0xF1FA
};

// Frame headers are read as sixteen bytes. Keep their eight-byte decoder
// prefix distinct from the unexamined trailing bytes of that file read.
struct FlicFrameChunk {
    DataChunk header_;          // +0x00  fields consumed by decode_chunk
    unsigned char slack_[8];          // +0x08  slack the 0x10-byte frame fetches fill
};

 /*
  * Flic class
  *
  * No base class: the constructor's first call is straight to
  * `??0Buffer@@QAE@XZ` on `this + 4`, and its second is to
  * `??0Palette@@QAE@XZ` on `this + 0x5BC` - both ordinary members
  * auto-constructing in declaration order, not a base-class chain.
  */
class Flic {
 public:
  Flic();
  ~Flic() {
    close();
  }
  void close();
  void stub4();
  void stub5();
  void stub6();
  void stub7();
  void stub8();
  int init(Buffer *buffer, char *file_name, int x, int y, int transparent);
  int decode_frame(int x, int y);
  int decode_frame_with_transparency(int x, int y);
  int skip_frame();
  int advance_to_frame(int frame);
  int rewind();
  // Native4723EF configures the decoder's palette-index shift at +0x5A4;
  // decode_byte_run/decode_delta_flc add it to decoded pixel indices.
  void set_palette_offset(int offset) { palette_offset_ = offset; }
  void decode_byte_run();
  void decode_delta_flc();
  void decode_byte_run_trans();
  void decode_delta_flc_trans();
  void decode_fli_copy();
  void decode_fli_copy_trans();
  void decode_black_trans();
  void decode_chunk(DataChunk *chunk);
  void fill();
  void capture_background();

  // Diplomacy animation methods decode at these stored coordinates and pass
  // the corresponding destination bounds to their owner window.
  int decode_stored_frame() {
    return decode_frame(static_cast<int>(origin_x_),
                        static_cast<int>(origin_y_));
  }
  RECT *update_rect() { return &update_rect_; }
  int decoded_width() const { return static_cast<int>(decoded_width_); }
  int decoded_height() const { return static_cast<int>(decoded_height_); }
  int frame_count() const { return static_cast<int>(header_.frames_); }
  void set_transparent_index(unsigned char index) { transparent_index_ = index; }
  unsigned int header_interval() const { return header_.field_10_; }

 private:
  // Pixel key used by the transparent decoders; only the low byte is ever
  // stored (`mov byte ptr [esi], bl`), not a decoder-mode bitfield.
  unsigned char transparent_index_;  // 0x0
  Buffer background_buffer_;    // 0x4
  // RECOVERY_MEMBER: v1 Flic update_rect_ 0x58C 0x0043F190
  RECT update_rect_;  // passed to GraphicWin::soft_update
  // init copies the 16-bit header dimensions here; fill and the decoders
  // consume them as the destination buffer's dimensions. Original accesses
  // are dword-wide. Both are int: ReportWin::draw_sat halves the width with a
  // signed divide (cdq at 0x0049FB00..), as it does the height (H8 2026-11-26).
  // Public: ReportWin::draw_sat (0x0049FB00) reads them as plain members; the
  // accessors' inline `this` adds an alias barrier the image does not have.
public:
  // RECOVERY_MEMBER: v1 Flic decoded_width_ 0x59C 0x00629E50
  int decoded_width_;
  // RECOVERY_MEMBER: v1 Flic decoded_height_ 0x5A0 0x00629E50
  int decoded_height_;
private:
  // MonuWin sets this palette-index offset. Decoders retain their original
  // per-format truncation and signed-byte behavior when applying it.
  unsigned int palette_offset_;
  Buffer *destination_buffer_;
  // init and decode_frame store their int x/y arguments here; decoder
  // destinations and update rectangles read them back as the buffer origin.
  // RECOVERY_MEMBER: v1 Flic origin_x_ 0x5AC 0x0043F190
  unsigned int origin_x_;
  // RECOVERY_MEMBER: v1 Flic origin_y_ 0x5B0 0x0043F190
  unsigned int origin_y_;
  // init clears this word and sets bit 0 after its header-magic check; its
  // transparency argument controls bit 1. Keep the observed word storage.
  // RECOVERY_MEMBER: v1 Flic decoder_flags_ 0x5B4 0x00629E50
  unsigned int decoder_flags_;
  FILE *file_;
  // A REAL embedded Palette, not a pointer: the constructor
  // placement-constructs it (`lea ecx,[esi+0x5bc]; call ??0Palette@@QAE@XZ`)
  // and the destructor tears it down the same way
  // (`call ??1Palette@@QAE@XZ`), both on `this + 0x5BC` directly.
  Palette palette_;  // 0x5BC, spans to 0xA10 (sizeof(Palette) == 0x454)
  // Was `field_5C0_[329]` before `palette_` became a real object; shifted by
  // sizeof(Palette) - 4 so the total extent this class already claimed
  // (0x5C0 + 329*4 == 0xAE4) is unchanged: 0xA10 + 53*4 == 0xAE4.
  // That blob is now split into the named members below; the extent is
  // unchanged and still ends at 0xAE4.
  int frame_;                // 0xA10  frames decoded since the last wrap
  FliHeader header_;         // 0xA14  the 128-byte file header
  unsigned char field_A94_[0x20];  // 0xA94  no decoded body addresses this gap
  FlicFrameChunk chunk_;          // 0xAB4  frame bytes in flight
  FlicFrameChunk first_frame_;    // 0xAC4  saved first-frame bytes
  FlicFrameChunk second_frame_;   // 0xAD4  saved loop-point bytes
};

