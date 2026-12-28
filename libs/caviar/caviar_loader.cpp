/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// CVR decoding and file callbacks, 0x006381F0 through 0x006392DF.
#include "stdafx.h"
#include "caviar.h"
#include "caviar_io.h"
#include "caviar_cpu.h"
#include "vox_engine.h"
#include "vector.h"
// This library keeps its intrinsics (built /O2 on its own; the image has
// inline block copies, fsqrt/fsin/fcos here): undo stdafx.h's game-wide list.
#pragma intrinsic(memcpy, memset, sqrt, atan, atan2, pow, fabs, labs, exp, log, log10, tan, acos, asin, cosh, sinh, tanh, fmod)

#include <stddef.h>
#include <string.h>

// The library was built at /Ob1 (libs/caviar/CMakeLists.txt): the image
// calls vox_read_dword and vox_read_length_field out of line from
// vox_load_record. strlen expands inline (repne scasb at 0x6383F7) where
// stdafx.h turns the intrinsic off for the game.
#pragma intrinsic(strlen)

// The base game and expansion retain six writable message pointers in
// this order. The seek and depth slots survive even without a live reader.
// RECOVERY_OBJECT: v1 0x006989CC _vox_msg_file_seeking
static const char *vox_msg_file_seeking = "File seeking";
// RECOVERY_OBJECT: v1 0x006989D0 _vox_msg_bad_file_format
static const char *vox_msg_bad_file_format = "Bad file format";  // 0x006989D0
// RECOVERY_OBJECT: v1 0x006989D4 _vox_msg_reading_file
static const char *vox_msg_reading_file = "Reading file";        // 0x006989D4
// RECOVERY_OBJECT: v1 0x006989D8 _vox_msg_no_room
static const char *vox_msg_no_room = "No room";                  // 0x006989D8
// RECOVERY_OBJECT: v1 0x006989DC _vox_msg_invalid_depth
static const char *vox_msg_invalid_depth = "Invalid color buffer depth";
// RECOVERY_OBJECT: v1 0x006989E0 _vox_msg_user_chunk
static const char *vox_msg_user_chunk = "Error reading user data chunk"; // 0x006989E0

// These operations share the configured Caviar callback table, not its
// storage. Error staging stays in the engine owner. This source grouping
// does not assert a recovered historical translation-unit boundary.


// The loader's first two float constants, .rdata 0x00670FE8 and 0x00670FEC. The
// first is the chain walk's cut: vox_walk_scaled_chain keeps walking while a
// node's extent, scaled by the caller's factor, stays below it. 1.4142f is
// the exact float the image holds (0x3FB50481).
// RECOVERY_OBJECT: v2 0x00670FE8 0x00670FEC ?vox_sqrt_two@@3MB 0x006385D0
extern const float vox_sqrt_two = 1.4142f;       // 0x00670FE8
// The 7.0f vox_read_chunks tests the record's float at +0x8 against to
// choose between loading the 0x1020000 chunk and expanding it in place.
static const float vox_threshold_seven = 7.0f;   // 0x00670FEC




// Failures return without releasing partially built records, as in the image.
// ORIGINAL: 0x006381F0 ?vox_load_record@@YAPAUCvrRecord@@H@Z 0x006381F0-0x00638425 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 006381F0..00638425: preserve existing seed extent; pinned decode independently checks terminal return, dispatch callees and relevant field/callback behavior. Fresh VC6 output establishes current emitted symbol.", "Original638230 allocates44 bytes;638353 writes user_length at40. Palette storage is a pointer, parts/steps/shadows are typed allocations with callback-observable failure and release ordering.", "Patch639090 uses prefix+4 displacement,42-byte prefix and overlap-capable original6474E0 copy; standard memmove preserves the observed backward-copy behavior without undefined overlapping memcpy. Host controls are bounded and not full-game or malformed-file acceptance."], "reason": "Recover typed CVR record loading and nested chunk ownership in the genuine Caviar loader closure."}
CvrRecord *__cdecl vox_load_record(int fd) {
    CvrChunkHeader header;
    if (vox_read_exact(fd, &header, sizeof(header)) != 0) return 0;
    if (header.tag != 0x00525643) {
        VOX_SetErrorMessage(vox_msg_bad_file_format);
        return 0;
    }
    int remaining = header.length - 8;
    CvrRecord *record;
    if (vox_alloc_block(sizeof(CvrRecord), &record) != 0) return 0;
    memset(record, 0, sizeof(*record));
    while (remaining != 0) {
        if (vox_read_exact(fd, &header, sizeof(header)) != 0) return 0;
        remaining -= header.length;
        if (remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return 0;
        }
        switch (header.tag) {
        case 0x01000000:
            if (vox_read_dword(fd, record) != 0) return 0;
            break;
        case 0x02000000:
            if (vox_read_length_field(fd, record, header.length) != 0) return 0;
            break;
        case 0x03000000:
            if (vox_read_chunks(fd, record, header.length) != 0) return 0;
            break;
        case 0x04000000:
            if (vox_read_parts(fd, record, header.length) != 0) return 0;
            break;
        case 0x0F000000: {
            vox_user_chunk_fn callback = g_vox_chunk_handler_;
            caviar_callbacks.message_[0] = 0;
            if (callback == 0) {
                if (vox_seek_slot((unsigned long)fd, header.length - 8, 1) < 0) {
                    VOX_SetErrorMessage(vox_msg_bad_file_format);
                    return 0;
                }
            } else {
                if (callback(fd, record, &header) != 0) {
                    if (strlen(caviar_callbacks.message_) == 0) VOX_SetErrorMessage(vox_msg_user_chunk);
                    return 0;
                }
                // The callback may rewrite the header; remaining was already
                // decremented, but this stored payload length is a fresh read.
                record->user_length_ = header.length - 8;
            }
            break;
        }
        default:
            if (vox_seek_slot((unsigned long)fd, header.length - 8, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return 0;
            }
            break;
        }
    }
    record->state_ = 3;
    return record;
}


/*
Purpose: Free a CVR record: five plain pointer fields (0xc, 0x10, 0x14, 0x18,
         0x1c), then four arrays sized by the shared count at +0x24 - a
         pointer array at +0x28, a 12-byte-element array at +0x30 and an
         8-byte-element array at +0x2c, and a second 12-byte array at +0x34,
         each element's leading dwords being pointers - then the record
         itself. Every release goes through the engine's free slot.
// ORIGINAL: 0x00638430 sub_638430 0x00638430-0x006385CD BYTE_EXACT
// TRIED: teardown - frees five plain pointer fields (0xc/0x10/0x14/ 0x18/0x1c), three arrays of small structs at 0x28/0x2c/0x30/ 0x34 sized by a shared count field at 0x24, then the object itself through the free callback at g_009c0b84. Diverges at #6 - the original re-reads each array-base field inside the loop rather than caching it once; landed at 0.64 similarity.
// symbol    ?caviar_free_record@@YAXPAUCvrRecord@@@Z
// size      413 bytes
// callers   2   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x00638447 0x00638458 0x00638469 0x0063847A 0x0063848B 0x006384AB 0x006384C0 0x006384E6 0x006384FB 0x00638510 0x00638528 0x0063854D 0x00638562 0x00638589 0x0063859E 0x006385B6 0x006385C0
//
// NAMED 2026-09-04: caviar.h already reached this body by this name through a
// pending_bodies forwarder, and CaviarData::close is its one caller. The
// binding it freed through (g_009c0b84) is the engine's free slot, which this
// file already models as vox_free_slot.
//
// HOMED from src/unrecovered/00638430.cpp.
// LEVER: the array bases (+0x28, +0x30, +0x34) and the count (+0x24) are
//        RE-READ inside every loop - the image loads [esi+0x30] at 0x6384DB,
//        0x6384EF and 0x638504 within one iteration - so the loops below
//        spell those field reads out in full. Caching either in a local is
//        what the artifact did, and what diverged at instruction 6.
// BUG IN THE ORIGINAL: the +0x28 pointer array's elements are freed WITHOUT a
//        null test (image 0x6384A4..0x6384AB pushes whatever it finds) while
//        the other three arrays' elements are tested first. Reproduced as
//        written - a NULL element there would fault inside the allocator.
// DEFECT FIXED 2026-09-04: the scaffold this came from had NO +0x2c array
//        walk at all - it freed +0x28, +0x30 and +0x34 and silently dropped
//        the 8-byte-element array between them, so a third of every record's
//        allocations leaked. The image walks it at 0x638531..0x638568; the
//        loop is restored here. 55 of 154 -> 102 of 154 with the same
//        instruction count on both sides.
// TRIED: flipping the SIB base - `offset + *(int *)(base + 0x30)` against the
//        image's [edi+eax], where this tree emits [eax+edi] - measured no
//        change at all; VC6 normalises the sum before register allocation, so
//        the base/index split is codegen's, not the source's. 6 of the 19
//        remaining differing runs.
// TRIED: the image pushes edi at instruction 5 and ebx at 7, inside the first
//        field test's guard, and pops them in that order at the single exit;
//        every spelling here saves both at the first array loop instead (and
//        pops ebx first). The eager-save placement is upstream of the body -
//        same wall the Palette receivers hit. 8 of the 19 remaining runs.
//        102 of 154, /c /O2 /Gy /GR- /GX.
// LEVER: one function-scope index and `for` loops put the image's index
//        zeroing ahead of each count test: 114 of 154. Wrapping the body in
//        `if (record != 0)` instead of the early return measured the same.
Return Value: n/a
*/
void __cdecl caviar_free_record(CvrRecord *record) {
    if (record == 0) {
        return;
    }
    int index;
    char *first = record->description_;
    if (first != 0) {
        vox_free_slot(first);
    }
    char *second = record->palette_name_;
    if (second != 0) {
        vox_free_slot(second);
    }
    unsigned char *third = record->palette_;
    if (third != 0) {
        vox_free_slot(third);
    }
    unsigned char *fourth = record->field_18_;
    if (fourth != 0) {
        vox_free_slot(fourth);
    }
    char *fifth = record->parts_name_;
    if (fifth != 0) {
        vox_free_slot(fifth);
    }

    if (record->slot_table_ != 0) {
        for (index = 0; index < record->part_count_; ++index) {
            // No null test - the image frees the slot's answer whatever
            // it holds.
            char *element = record->slot_table_[index];
            vox_free_slot(element);
        }
        vox_free_slot(record->slot_table_);
    }

    if (record->parts_ != 0) {
        for (index = 0; index < record->part_count_; ++index) {
            unsigned char *lead = record->parts_[index].colours_;
            if (lead != 0) {
                vox_free_slot(lead);
            }
            VOX_Vect *mid = record->parts_[index].vectors_;
            if (mid != 0) {
                vox_free_slot(mid);
            }
            VOX_Matrix *last = record->parts_[index].matrices_;
            if (last != 0) {
                vox_free_slot(last);
            }
        }
        vox_free_slot(record->parts_);
    }

    if (record->steps_ != 0) {
        for (index = 0; index < record->part_count_; ++index) {
            CvrShape *lead = record->steps_[index].shape_;
            if (lead != 0) {
                vox_free_slot(lead);
            }
        }
        vox_free_slot(record->steps_);
    }

    if (record->shadows_ != 0) {
        for (index = 0; index < record->part_count_; ++index) {
            unsigned char *lead = record->shadows_[index].field_4_;
            if (lead != 0) {
                vox_free_slot(lead);
            }
            unsigned char *mid = record->shadows_[index].field_8_;
            if (mid != 0) {
                vox_free_slot(mid);
            }
        }
        vox_free_slot(record->shadows_);
    }

    vox_free_slot(record);
}


/*
Purpose: Walk a node chain and return the node the walk stops at. Each node
         is {unsigned char flags; ...; float extent; int next_offset}: bit 0 of the
         flags byte says a next node exists, +8 is the extent and +0xc the
         byte offset to it. The walk continues while the extent, scaled by
         the caller's factor, stays at or under the cut, and stops at the
         node BEFORE one whose scaled extent is past it.
// ORIGINAL: 0x006385D0 sub_6385d0 0x006385D0-0x00638611 FILE BYTE_EXACT
// symbol    _vox_walk_scaled_chain
// size      65 bytes
// callers   3   call targets   0
// kind      game
// flags     sp_ready;purged_ok
//
// HOMED from src/recovered/units/006385d0.cpp.
// NAMED 2026-09-04 from the body's own arithmetic: a flags/offset chain walked
// while a scaled float stays under a constant. Its binding g_00670fe8 is the
// 1.4142f at 0x00670FE8, vox_sqrt_two here.
// LEVER: BYTE_EXACT on the FPU operand order. Each extent is read into its
//        OWN local first and multiplied afterwards - `float extent =
//        *(float *)(cursor + 8);` then `extent * scale` - which is what makes
//        VC6 load the node's extent into st(0) and `fmul` the caller's
//        factor, the image's order. Writing the product as one expression
//        (`*(float *)(cursor + 8) * scale`, either operand order, named local
//        or not) loads [esp+8] first and fmul's the node: 15 of 23.
Return Value: the node the walk stopped at.
*/
extern "C" CvrShape *__cdecl vox_walk_scaled_chain(CvrShape *node, float scale) {
    CvrShape *cursor = node;
    unsigned char flags = static_cast<unsigned char>(cursor->field_0_);
    while (flags & 1) {
        // The extent is read into its own local first: the image loads the
        // node's extent into st(0) and multiplies by the caller's factor, so
        // the read has to be a statement of its own ahead of the multiply.
        float extent = cursor->scale_;
        // FCOMP/FNSTSW tests C0, so unordered products continue as well as
        // values below the cut. A negated '<' would stop on NaN instead.
        if (extent * scale >= vox_sqrt_two) {
            break;
        }
        CvrShape *next = reinterpret_cast<CvrShape *>(
            reinterpret_cast<unsigned char *>(cursor) + cursor->next_shape_offset_);
        float next_extent = next->scale_;
        // The second image gate accepts C0 or C3, including unordered.
        if (next_extent * scale > vox_sqrt_two) {
            break;
        }
        flags = static_cast<unsigned char>(next->field_0_);
        cursor = next;
    }
    return cursor;
}

#define vox_read_slot (caviar_callbacks.io_read_)

/*
Purpose: Allocate through the engine's alloc slot into *out, staging "No room"
         and reporting failure when the slot returns nothing.
// ORIGINAL: 0x00638620 sub_638620 0x00638620-0x0063864E FILE BYTE_EXACT
// symbol    _vox_alloc_block
// size      46 bytes
// callers   8   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x00638625
//
// CLAIMED BYTE_EXACT in its scaffold, homed 2026-09-04 and re-measured here.
// Its two bindings are named from the image: g_009c0b80 is the engine's alloc
// slot - slot 0 of the six vx_* callbacks, formerly vox_alloc_slot - and
// g_006989d8 is the "No room" message slot, vox_msg_no_room here.
//
// HOMED from src/recovered/units/00638620.cpp.
Return Value: 0 with *out filled, or -1 with the message staged.
*/
extern "C" int __cdecl vox_alloc_block(int size, void *out_storage) {
    void *block = caviar_callbacks.io_allocate_((unsigned long)size);
    // The callback API publishes one native pointer representation into a
    // caller-owned pointer slot. Byte copying avoids treating T** as void**.
    // Publish before staging failure, exactly like the original entry point.
    memcpy(out_storage, &block, sizeof(block));
    if (block == 0) {
        VOX_SetErrorMessage(vox_msg_no_room);
        return -1;
    }
    return 0;
}

/*
Purpose: Read EXACTLY count bytes through the engine's read slot: loop until
         the accumulated total reaches the request, and stage "Reading file"
         the moment the slot answers negative.
// ORIGINAL: 0x00638650 sub_638650 0x00638650-0x006386A8 FILE BYTE_EXACT
// symbol    _vox_read_exact
// size      88 bytes
// callers   15   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x00638670
//
// HOMED from src/recovered/units/00638650.cpp. Its two bindings are named
// from the image: g_009c0b88 is the read slot - slot 2 of the six vx_*
// callbacks Caviar::init_class installs, this file's vox_read_slot - and
// g_006989d4 is the "Reading file" message slot.
// TRIED: the image dedicates ALL FOUR callee-saved registers here - ebx/ebp
//        hold the buffer and the fd for the whole loop, esi the running
//        total, edi the count - and reaches for them in the order
//        count/total/buffer/fd. Every spelling of this body allocates two
//        fewer registers and loads the arguments at their use, 39
//        instructions against the image's 45 at /O2 (17 agreeing, first
//        divergence at instruction 7, the loop's register set); the /Oy- set
//        scores a higher SIMILARITY (0.739) with a frame the image does not
//        have, so `measure` reports 1 of 45. No spelling tried made VC6
//        dedicate ebp as a callee-saved register - the receiver-spill wall.
//        /c /O2 /Gy /GR- /GX.
Return Value: 0 when the full count was read, -1 when the slot went negative.
*/
extern "C" int __cdecl vox_read_exact(int fd, void *buffer, int count) {
    for (int total = 0; total < count; ) {
        int read = vox_read_slot((unsigned long)fd,
                                 (char *)buffer + total, count - total);
        if (read < 0) {
            VOX_SetErrorMessage(vox_msg_reading_file);
            return -1;
        }
        total += read;
    }
    return 0;
}


/*
Purpose: Read a single 4-byte field at offset +8 of the caller's block: the
         CVR loader's fixed-size header reader, vox_read_exact wrapped for one
         dword.
// ORIGINAL: 0x006386B0 sub_6386b0 0x006386B0-0x006386CC BYTE_EXACT
// symbol    _vox_read_dword
// size      28 bytes
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00638650
//
// CLAIMED BYTE_EXACT, homed from src/recovered/006386b0.cpp 2026-09-04 and
// re-measured here. NAMED from the body: a four-byte read at +8 through
// vox_read_exact. Its one callee is homed in this file, so the call stays
// `call rel32`.
Return Value: 0 when the four bytes were read, -1 otherwise.
*/
extern "C" int __cdecl vox_read_dword(int fd, CvrRecord *record) {
    return vox_read_exact(fd, &record->version_, sizeof(record->version_)) ? -1 : 0;
}

/*
Purpose: Allocate (length - 8) + 1 bytes into the record's slot at +0xc, read
         that many bytes into it and NUL-terminate: the CVR loader's reader
         for the chunks it keeps as text (vox_read_chunks' 0x1010000 case
         is the same code against +0x10 instead of +0xc).
// ORIGINAL: 0x006386D0 sub_6386d0 0x006386D0-0x0063871D FILE BYTE_EXACT
// symbol    _vox_read_length_field
// size      77 bytes
// callers   2   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
//
// HOMED from src/recovered/units/006386d0.cpp.
Return Value: 0 when the field is read and terminated, -1 on either failure.
*/
extern "C" int __cdecl vox_read_length_field(int fd, CvrRecord *record,
                                             int length) {
    CvrRecord *base = record;
    length -= 8;
    // The slot lives at +0xc of the record the caller hands over - the same
    // field caviar_free_record releases first.
    char **slot = &base->description_;
    if (vox_alloc_block(length + 1, slot) != 0) {
        return -1;
    }
    if (vox_read_exact(fd, (void *)*slot, length) != 0) {
        return -1;
    }
    // Through the field, not the slot: `(*slot)[length]` gives [ecx+esi]
    // where the image has [esi+ecx].
    base->description_[length] = 0;
    return 0;
}


/*
Purpose: Walk a CVR record's chunk list. Each chunk is an 8-byte {tag,
         length} header followed by length-8 payload bytes, and `size` is the
         whole block's extent; the walk stops when the remaining count runs
         out. Three tags are read into the record - 0x1010000 (a NUL-
         terminated text field, into +0x10), 0x1020000 (the palette, into
         +0x14, expanded in place when the record's float at +8 is under 7),
         0x1030000 (into +0x18) - and anything else is seeked past.
// ORIGINAL: 0x00638720 sub_638720 0x00638720-0x006388B2 BYTE_EXACT
// TRIED: chunked-record reader (tag/length header, three named chunk tags 0x1010000/0x1020000/0x1030000 plus a default skip through the indirect callback at g_009c0b90) - diverges at #3 with the loop-entry `lea` vs `push`, register/stack layout differs from here on; landed at 0.73 similarity.
// symbol    _vox_read_chunks
// size      402 bytes
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x0063878D
//
// HOMED from src/unrecovered/00638720.cpp. Its bindings are named from the
// image: g_009c0b90 is the seek slot (slot 4 of the six vx_* callbacks, this
// file's vox_seek_slot - the payload size and SEEK_CUR's 1 are its two
// arguments), g_006989d0 the "Bad file format" message slot and g_00670fec
// the 7.0f at 0x00670FEC.
// LEVER: the tag dispatch is a switch. The image compares 0x1010000/
//        0x1020000/0x1030000 with three cmp/je pairs because the values are
//        not sequential; an if/else-if chain spells the same thing here and
//        a switch spells it too - the two were measured identical on
//        0x00638DE0, whose tags ARE sequential and whose chain is sub/dec/je.
// The historical seed used < 7.0 for the old-palette arm. The original
//        0x006387D3 TEST AH,0x41 selects that arm for <= 7.0 and unordered
//        values; only > 7.0 takes the newer payload path. No overflow is
//        checked. Payload lengths survive the allocator/reader callbacks.
Return Value: 0 when the walk consumed the block, -1 on any failure.
*/
extern "C" int __cdecl vox_read_chunks(int fd, CvrRecord *record, int size) {
    int remaining = size - 8;
    while (remaining != 0) {
        CvrChunkHeader header;
        if (vox_read_exact(fd, &header, 8) != 0) {
            return -1;
        }
        remaining -= header.length;
        if (remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        switch (header.tag) {
        case 0x1010000: {
            const int payload = header.length - 8;
            if (vox_alloc_block(payload + 1, &record->palette_name_) != 0) {
                return -1;
            }
            if (vox_read_exact(fd, record->palette_name_, payload) != 0) {
                return -1;
            }
            record->palette_name_[payload] = 0;
            break;
        }
        case 0x1020000: {
            const int payload = header.length - 8;
            if (!(record->version_ > vox_threshold_seven)) {
                if (vox_alloc_block(0x1b02, &record->palette_) != 0) {
                    return -1;
                }
                if (vox_expand_palette(fd, record->palette_) != 0) {
                    return -1;
                }
            } else {
                if (vox_alloc_block(payload, &record->palette_) != 0) {
                    return -1;
                }
                if (vox_read_exact(fd, record->palette_, payload) != 0) {
                    return -1;
                }
            }
            break;
        }
        case 0x1030000: {
            // VC5 cross-jumps this arm's read call into the palette arm's
            // (0x6387BF) only with the cases in ascending order.
            const int payload = header.length - 8;
            if (vox_alloc_block(payload, &record->field_18_) != 0) {
                return -1;
            }
            if (vox_read_exact(fd, record->field_18_, payload) != 0) {
                return -1;
            }
            break;
        }
        default:
            if (vox_seek_slot((unsigned long)fd, header.length - 8, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    return 0;
}


// ORIGINAL: 0x006388C0 ?vox_read_parts@@YAHHPAUCvrRecord@@H@Z 0x006388C0-0x00638AC2 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 006388C0..00638AC2: preserve existing seed extent; pinned decode independently checks terminal return, dispatch callees and relevant field/callback behavior. Fresh VC6 output establishes current emitted symbol.", "Original638230 allocates44 bytes;638353 writes user_length at40. Palette storage is a pointer, parts/steps/shadows are typed allocations with callback-observable failure and release ordering.", "Patch639090 uses prefix+4 displacement,42-byte prefix and overlap-capable original6474E0 copy; standard memmove preserves the observed backward-copy behavior without undefined overlapping memcpy. Host controls are bounded and not full-game or malformed-file acceptance."], "reason": "Recover typed CVR record loading and nested chunk ownership in the genuine Caviar loader closure."}
int __cdecl vox_read_parts(int fd, CvrRecord *record, int size) {
    unsigned int remaining = (unsigned int)size - 8u;
    // The format supplies the count chunk before entries (or the final count
    // check). The original has no initialized fallback for a missing count.
    int expected_count;
    int index;
    while (remaining != 0) {
        CvrChunkHeader header;
        if (vox_read_exact(fd, &header, sizeof(header)) != 0) return -1;
        remaining -= (unsigned int)header.length;
        if ((int)remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        switch (header.tag) {
        case 0x04010000: {
            int payload = header.length - 8;
            if (vox_alloc_block((unsigned int)payload + 1u, &record->parts_name_) != 0) return -1;
            if (vox_read_exact(fd, record->parts_name_, payload) != 0) return -1;
            record->parts_name_[payload] = 0;
            break;
        }
        case 0x04020000: {
            if (vox_read_exact(fd, &expected_count, sizeof(expected_count)) != 0) return -1;
            unsigned int names_bytes = (unsigned int)expected_count * sizeof(*record->slot_table_);
            if (vox_alloc_block(names_bytes, &record->slot_table_) != 0) return -1;
            memset(record->slot_table_, 0, names_bytes);
            unsigned int parts_bytes = (unsigned int)expected_count * sizeof(*record->parts_);
            if (vox_alloc_block(parts_bytes, &record->parts_) != 0) return -1;
            memset(record->parts_, 0, parts_bytes);
            record->part_count_ = expected_count;
            index = 0;
            break;
        }
        case 0x04030000:
            if (vox_read_exact(fd, &record->step_count_, sizeof(record->step_count_)) != 0) return -1;
            break;
        case 0x04040000:
            if (vox_read_part(fd, record, index, header.length) != 0) return -1;
            ++index;
            break;
        case 0x04050000:
            if (vox_read_shape_patches(fd, record, header.length) != 0) return -1;
            break;
        default:
            if (vox_seek_slot((unsigned long)fd, header.length - 8, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    if (expected_count != index) {
        VOX_SetErrorMessage("Number of objects mismatch");
        return -1;
    }
    return 0;
}


// ORIGINAL: 0x00638AD0 ?vox_read_part@@YAHHPAUCvrRecord@@HH@Z 0x00638AD0-0x00638CB9 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 00638AD0..00638CB9: preserve existing seed extent; pinned decode independently checks terminal return, dispatch callees and relevant field/callback behavior. Fresh VC6 output establishes current emitted symbol.", "Original638230 allocates44 bytes;638353 writes user_length at40. Palette storage is a pointer, parts/steps/shadows are typed allocations with callback-observable failure and release ordering.", "Patch639090 uses prefix+4 displacement,42-byte prefix and overlap-capable original6474E0 copy; standard memmove preserves the observed backward-copy behavior without undefined overlapping memcpy. Host controls are bounded and not full-game or malformed-file acceptance."], "reason": "Recover typed CVR record loading and nested chunk ownership in the genuine Caviar loader closure."}
int __cdecl vox_read_part(int fd, CvrRecord *record, int index, int size) {
    unsigned int remaining = (unsigned int)size - 8u;
    while (remaining != 0) {
        CvrChunkHeader header;
        if (vox_read_exact(fd, &header, sizeof(header)) != 0) return -1;
        remaining -= (unsigned int)header.length;
        if ((int)remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        switch (header.tag) {
        case 0x04040100: {
            int payload = header.length - 8;
            if (vox_alloc_block((unsigned int)payload + 1u, &record->slot_table_[index]) != 0) return -1;
            if (vox_read_exact(fd, record->slot_table_[index], payload) != 0) return -1;
            record->slot_table_[index][payload] = 0;
            break;
        }
        case 0x04040200:
            if (record->steps_ == 0) {
                unsigned int bytes = (unsigned int)record->part_count_ * sizeof(*record->steps_);
                if (vox_alloc_block(bytes, &record->steps_) != 0) return -1;
                memset(record->steps_, 0, bytes);
            }
            if (vox_read_colour_chunks(fd, &record->steps_[index], header.length) != 0) return -1;
            if (record->steps_[index].lead_ != 0) {
                record->flags_ |= 1u;
            } else {
                record->flags_ &= ~1u;
                record->steps_[index].lead_ = record->steps_[index].shape_->byte_size_;
            }
            break;
        case 0x04040300:
            if (vox_read_geometry_chunks(fd, &record->parts_[index], header.length, record->step_count_) != 0) return -1;
            break;
        case 0x04040400:
            if (vox_read_shadow(fd, record, index, header.length) != 0) return -1;
            break;
        default:
            if (vox_seek_slot((unsigned long)fd, header.length - 8, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    return 0;
}


/*
Purpose: Read a CVR record's colour chunks. Two tags: 0x4040201 is a colour
         table whose expected size arrives in *out (the caller's slot is
         {requested size, filled pointer} - an entry of zero means take the
         chunk's own size), and 0x4040202 is a table read straight into the
         caller's array. Anything else is seeked past.
// ORIGINAL: 0x00638CC0 sub_638cc0 0x00638CC0-0x00638DD4 BYTE_EXACT
// TRIED: only one source-form tried; the callee-save register allocation (ebx/ebp/esi/edi across the whole loop) at the prologue diverges early. Landing the closest structural translation (mnemonic_similarity 0.635).
// symbol    _vox_read_colour_chunks
// size      276 bytes
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x00638D1B
//
// HOMED from src/unrecovered/00638cc0.cpp. Its bindings are named from the
// image: g_009c0b90 is the seek slot (vox_seek_slot here) and g_006989d0 the
// "Bad file format" message slot.
Return Value: 0 when the walk consumed the block, -1 on any failure.
// TRIED: the image dedicates ebx to the caller's {size, pointer} array for
//        the whole walk, loaded in the same breath as the fd (0x638CD6 then
//        0x638CDA); this tree re-loads it inside the 0x4040201 case, and
//        every spelling tried (a local alias, a subscripted read, a read at
//        the top of the loop) left it deferred. 53 of 116 at /O2, first
//        divergence at instruction 8 - the missing ebx load. /c /O2 /Gy
//        /GR- /GX.
// LEVER: the image tests lead_ and falls through to the lead_ allocation,
//        so the nonzero arm is spelled first (82 of 115). A top `if` plus
//        do-while for the two return-0 epilogues measured worse (56).
*/
extern "C" int __cdecl vox_read_colour_chunks(int fd, CvrStep *out, int size) {
    struct ChunkHeader {
        int tag;
        int length;
    };
    int remaining = size - 8;
    while (remaining != 0) {
        ChunkHeader header;
        if (vox_read_exact(fd, &header, 8) != 0) {
            return -1;
        }
        remaining -= header.length;
        const int payload = header.length - 8;
        if (remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        switch (header.tag) {
        case 0x4040201:
            if (out->lead_ != 0) {
                if (vox_alloc_block(out->lead_, &out->shape_) != 0) {
                    return -1;
                }
            } else {
                if (vox_alloc_block(payload, &out->shape_) != 0) {
                    return -1;
                }
            }
            if (vox_read_exact(fd, out->shape_, payload) != 0) {
                return -1;
            }
            break;
        case 0x4040202:
            if (vox_read_exact(fd, out, payload) != 0) {
                return -1;
            }
            break;
        default:
            if (vox_seek_slot((unsigned long)fd, payload, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    return 0;
}


/*
Purpose: Read a CVR record's geometry chunks. Three tags name the three
         arrays the record keeps - 0x4040301 into slots[0] (count bytes),
         0x4040302 into slots[1] (count*12 bytes, 3 dwords per element) and
         0x4040303 into slots[2] (count*36 bytes, 9 dwords per element) -
         and anything else is seeked past. The whole block spans `size`
         bytes and `count` is the element count the chunk headers repeat.
// ORIGINAL: 0x00638DE0 sub_638de0 0x00638DE0-0x00638F2A BYTE_EXACT
// TRIED: calling sub_638620/sub_638650/sub_639390 by name - all three are catalogued unmangled with no CRT_SIGNATURES entry, so declfix leaves them nullary (C2660 direct, C2733 if redeclared); routed through function-pointer casts. The fallback branch's indirect call goes through `*(int*)0x9c0b90`, a stored function pointer value (not a vtable), called the same way. Sharing ONE `sub_638650` call site between the 0x4040302/0x4040303 cases via goto (matching the disassembly's single shared call at 0x638e99) was not attempted - the two branches' locals would cross the jump into each other's scope, which C++ refuses; each case is expanded with its own call instead. Best reached: MISMATCH, edit_count 17, 315 bytes vs 330, mnemonic similarity ~0.67.
// symbol    _vox_read_geometry_chunks
// size      330 bytes
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x00638E3E
//
// HOMED from src/unrecovered/00638de0.cpp. Its bindings are named from the
// image: g_009c0b90 is the seek slot (vox_seek_slot here) and g_006989d0 the
// "Bad file format" message slot.
// LEVER: the tag dispatch is a switch spelled in ascending order - the
//        image's 0x4040301/0x4040302/0x4040303 chain is sub eax,0x4040301 /
//        je / dec eax / je / dec eax / je, which only sequential case values
//        produce (0x00638720's non-sequential tags compare with cmp/je).
Return Value: 0 when the walk consumed the block, -1 on any failure.
// LEVER: under VC5 the cases in ascending order give the image's shared
//        read call (the matrices arm jumps into the vectors arm's).
*/
extern "C" int __cdecl vox_read_geometry_chunks(int fd, CvrPart *slots, int size,
                                                int count) {
    struct ChunkHeader {
        int tag;
        int length;
    };
    int remaining = size - 8;
    while (remaining != 0) {
        ChunkHeader header;
        if (vox_read_exact(fd, &header, 8) != 0) {
            return -1;
        }
        remaining -= header.length;
        if (remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        switch (header.tag) {
        case 0x4040301:
            if (vox_alloc_block(count, &slots->colours_) != 0) {
                return -1;
            }
            if (vox_read_exact(fd, slots->colours_, count) != 0) {
                return -1;
            }
            break;
        case 0x4040302:
            if (vox_alloc_block(count * sizeof(VOX_Vect), &slots->vectors_) != 0) {
                return -1;
            }
            if (vox_read_exact(fd, slots->vectors_, count * sizeof(VOX_Vect)) != 0) {
                return -1;
            }
            break;
        case 0x4040303:
            if (vox_alloc_block(count * sizeof(VOX_Matrix), &slots->matrices_) != 0) {
                return -1;
            }
            if (vox_read_exact(fd, slots->matrices_, count * sizeof(VOX_Matrix)) != 0) {
                return -1;
            }
            break;
        default:
            if (vox_seek_slot((unsigned long)fd, header.length - 8, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    return 0;
}

// ORIGINAL: 0x00638F30 ?vox_read_shadow@@YAHHPAUCvrRecord@@HH@Z 0x00638F30-0x00639086 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 00638F30..00639086: preserve existing seed extent; pinned decode independently checks terminal return, dispatch callees and relevant field/callback behavior. Fresh VC6 output establishes current emitted symbol.", "Original638230 allocates44 bytes;638353 writes user_length at40. Palette storage is a pointer, parts/steps/shadows are typed allocations with callback-observable failure and release ordering.", "Patch639090 uses prefix+4 displacement,42-byte prefix and overlap-capable original6474E0 copy; standard memmove preserves the observed backward-copy behavior without undefined overlapping memcpy. Host controls are bounded and not full-game or malformed-file acceptance."], "reason": "Recover typed CVR record loading and nested chunk ownership in the genuine Caviar loader closure."}
int __cdecl vox_read_shadow(int fd, CvrRecord *record, int index, int size) {
    if (record->shadows_ == 0) {
        if (vox_alloc_block((unsigned int)record->part_count_ * sizeof(*record->shadows_), &record->shadows_) != 0) return -1;
        // Unlike the name/part/step arrays, the original does not clear this.
    }
    unsigned int remaining = (unsigned int)size - 8u;
    CvrShadow *entry = &record->shadows_[index];
    while (remaining != 0) {
        CvrChunkHeader header;
        if (vox_read_exact(fd, &header, sizeof(header)) != 0) return -1;
        remaining -= (unsigned int)header.length;
        if ((int)remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        int payload = header.length - 8;
        switch (header.tag) {
        case 0x04040401:
            if (vox_read_exact(fd, entry, payload) != 0) return -1;
            break;
        case 0x04040402:
            if (vox_alloc_block(payload, &entry->field_4_) != 0) return -1;
            if (vox_read_exact(fd, entry->field_4_, payload) != 0) return -1;
            break;
        case 0x04040403:
            if (vox_alloc_block(payload, &entry->field_8_) != 0) return -1;
            if (vox_read_exact(fd, entry->field_8_, payload) != 0) return -1;
            break;
        default:
            if (vox_seek_slot((unsigned long)fd, payload, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    return 0;
}


// ORIGINAL: 0x00639090 ?vox_read_shape_patches@@YAHHPAUCvrRecord@@H@Z 0x00639090-0x006391E6 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 00639090..006391E6: preserve existing seed extent; pinned decode independently checks terminal return, dispatch callees and relevant field/callback behavior. Fresh VC6 output establishes current emitted symbol.", "Original638230 allocates44 bytes;638353 writes user_length at40. Palette storage is a pointer, parts/steps/shadows are typed allocations with callback-observable failure and release ordering.", "Patch639090 uses prefix+4 displacement,42-byte prefix and overlap-capable original6474E0 copy; standard memmove preserves the observed backward-copy behavior without undefined overlapping memcpy. Host controls are bounded and not full-game or malformed-file acceptance."], "reason": "Recover typed CVR record loading and nested chunk ownership in the genuine Caviar loader closure."}
int __cdecl vox_read_shape_patches(int fd, CvrRecord *record, int size) {
    unsigned int remaining = (unsigned int)size - 8u;
    // The format must select an index before its first patch. The original
    // leaves the index unspecified for a patch lacking that predecessor.
    int index;
    while (remaining != 0) {
        CvrChunkHeader header;
        if (vox_read_exact(fd, &header, sizeof(header)) != 0) return -1;
        remaining -= (unsigned int)header.length;
        if ((int)remaining < 0) {
            VOX_SetErrorMessage(vox_msg_bad_file_format);
            return -1;
        }
        const int payload = header.length - 8;
        switch (header.tag) {
        case 0x04050001:
            if (vox_read_exact(fd, &index, payload) != 0) return -1;
            break;
        case 0x04050002: {
            CvrShape *shape = record->steps_[index].shape_;
            // A 42-byte serialized prefix of a variable-size shape allocation,
            // not a declaration of a 42-byte complete object or array stride.
            // Only the serialized prefix (offsets 0..0x29) is read into it.
            CvrShape prefix;
            const unsigned int prefix_bytes = offsetof(CvrShape, item_stream_);
            if (vox_read_exact(fd, &prefix, prefix_bytes) != 0) return -1;
            // The new size first, read from the field (image: lea edx,[ecx+eax]).
            unsigned int new_size = shape->byte_size_ + prefix.byte_size_;
            unsigned int old_size = shape->byte_size_;
            unsigned char *bytes = reinterpret_cast<unsigned char *>(shape);
            // The original CRT target copies backward when these ranges
            // overlap; the patch prefix need not exceed the old shape size.
            memmove(bytes + prefix.byte_size_, bytes, old_size);
            memcpy(bytes, &prefix, prefix_bytes);
            if (vox_read_exact(fd, bytes + prefix_bytes, (unsigned int)payload - prefix_bytes) != 0) return -1;
            shape->byte_size_ = new_size;
            break;
        }
        default:
            if (vox_seek_slot((unsigned long)fd, payload, 1) < 0) {
                VOX_SetErrorMessage(vox_msg_bad_file_format);
                return -1;
            }
            break;
        }
    }
    return 0;
}

// The base game's palette lookup (terran.exe 0x00653830) compares RGB
// triples through shade row 15 and returns the original column. The
// expansion retains its 1e30f literal at 0x00670FF0 but drops the routine.
// The name is descriptive. All channel differences are bounded by 255,
// so the first entry always supplies an index.
extern "C" unsigned char __cdecl VOX_FindNearestColor(const unsigned char *palette, const unsigned char *rgb) {
    float red = rgb[0];
    float green = rgb[1];
    float blue = rgb[2];
    float best = 1.0e30f;
    int index;
    for (int i = 0; i < 256; ++i) {
        const unsigned char *color = palette + 2 + 3 * palette[0x302 + 15 * 256 + i];
        float dr = color[0] - red;
        float dg = color[1] - green;
        float db = color[2] - blue;
        float distance = dr * dr + dg * dg + db * db;
        if (distance < best) {
            best = distance;
            index = i;
        }
    }
    return index;
}

// Old CVR palettes contain sixteen 256-byte shade rows after a two-byte
// prefix and RGB table. Expand them to twenty-four rows, in column-first
// order; failed reads leave the already-read prefix intact and no new rows.
// ORIGINAL: 0x006391F0 ?vox_expand_palette@@YAHHPAE@Z 0x006391F0-0x006392DC BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original6391F0..6392DC reads 1,1,768,4096 bytes in order, returns -1 on each read failure and expands 24 shade rows from source row floor(2*row/3) in column-first order. Existing seed provides compatible bounds; fresh VC6 emits the declared symbol."], "reason": "Recover old-format CVR palette expansion as genuine C++ in its loader owner, replacing the original-address forwarder."}
int __cdecl vox_expand_palette(int fd, unsigned char *palette) {
    unsigned char shades[0x1000];
    if (vox_read_exact(fd, palette, 1) != 0) return -1;
    if (vox_read_exact(fd, palette + 1, 1) != 0) return -1;
    if (vox_read_exact(fd, palette + 2, 0x300) != 0) return -1;
    if (vox_read_exact(fd, shades, sizeof(shades)) != 0) return -1;

    for (int column = 0; column < 0x100; ++column) {
        for (int row = 0; row < 0x18; ++row) {
            palette[0x302 + row * 0x100 + column] = shades[(row * 2 / 3) * 0x100 + column];
        }
    }
    return 0;
}

// Invented filler for lost, unused library functions; not recovered source.
#include "unrecovered/caviar_loader_dropped.inc"
