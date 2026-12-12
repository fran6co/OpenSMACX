#include "sprite.h"
#include "heap.h"
#include "general.h"
#include <new>
#include <stdlib.h>

// Keep the allocator implementation separate so Sprite and Texture retain
// their original out-of-line allocation calls. Historical object boundaries
// and the original source filename remain unproved.

// Heap metadata borrows the arena. Freeing its storage ends that lifetime;
// invoking Heap::~Heap here would incorrectly free each interior region.
inline void TexHeap::release_allocations() {
    if (base_ != 0) {
        free(base_);
        base_ = 0;
    }

    if (blocks_ != 0) {
        // The image re-reads count_ for the loop test at every iteration, so
        // the bound stays an expression over the field rather than a local.
        for (int index = 0; index < static_cast<int>(count_ + 1u); ++index) {
            Heap *block = blocks_[index];
            if (block != 0) {
                free(block);
                blocks_[index] = 0;
            }
        }
        // The clear is spelled in both arms (r38). Inlined, one clear after the
        // test leaves configure's in-loop shutdown() site with a register zero
        // for blocks_ (BACKEND 75.8); the arm stores cross-jump into the image's
        // single store, and the out-of-line copies are unchanged.
        if (blocks_ != 0) {
            free(blocks_);
            blocks_ = 0;
        } else {
            blocks_ = 0;
        }
    }

}

// ORIGINAL: 0x00634FB0 ??0TexHeap@@QAE@XZ 0x00634FB0-0x00634FC0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:texheap-owner", "Native634FB0fourwordinitialization;634FC0ignores635050statusandreturnsthis;635050arena/table/20byteHeapallocations;635370/6353C0/634FE0sharedmemberconsumers.", "historical source:src/field_accessors.cpp"], "reason": "Recover source-owned typed arena and Heap-pointer table, genuine constructor and borrowed-region Heap lifetimes; initializer returns the native receiver. Preserve allocation order and native omissions, without invented global ownership."}
// symbol    ??0TexHeap@@QAE@XZ
TexHeap::TexHeap() {
    base_ = 0;
    blocks_ = 0;
    count_ = 0;
    capacity_ = 0;
}

// ORIGINAL: 0x00634FC0 ?UNK1@TexHeap@@QAEHH@Z 0x00634FC0-0x00634FD3 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:texheap-owner", "Native634FB0fourwordinitialization;634FC0ignores635050statusandreturnsthis;635050arena/table/20byteHeapallocations;635370/6353C0/634FE0sharedmemberconsumers.", "historical source:src/recovered/00634fc0.cpp"], "reason": "Recover source-owned typed arena and Heap-pointer table, genuine constructor and borrowed-region Heap lifetimes; initializer returns the native receiver. Preserve allocation order and native omissions, without invented global ownership."}
// symbol    ?initialize@TexHeap@@QAEPAU1@H@Z
TexHeap *TexHeap::initialize(int count) {
    configure(count);
    return this;
}

// ORIGINAL: 0x00634FE0 ?shutdown@TexHeap@@QAEXXZ 0x00634FE0-0x00635046 BYTE_EXACT
// size      102 bytes
// prototype void (__thiscall ?shutdown@TexHeap@@QAEXXZ)(TexHeap* this)
// callers   0   call targets   1
// kind      game
// flags     sp_ready;purged_ok
// calls     0x00644EF2
// 0x00634FE0  ?shutdown@TexHeap@@QAEXXZ  ->  ?shutdown@TexHeap@@QAEXXZ
//
// Purpose: cut the whole sheet heap down - the base block, then the block
// TABLE (count_ + 1 Heap entries, each released before the table itself),
// then the three counters.


void TexHeap::shutdown() {
    release_allocations();
    // WORKAROUND(volatile): configure's in-loop shutdown() site (0x635314) places the
    // count_/capacity_ stores before the pops as the image does (configure 5 -> 4 fe rows,
    // shutdown and the unit's other 4 exact unchanged). The remaining rows are the
    // known const 0#3 register zero (xor eax) instead of the image's immediates.
    static_cast<volatile uint32_t &>(count_) = 0;
    capacity_ = 0;
}

// PARKED (w1 r58): the in-loop shutdown() site (out of line at 0x6352B1) ends in a join block with count_/capacity_ = 0; the image stores two immediates, ours forms a scratch zero (`xor eax,eax`, MATCHING_GUIDE Z1/Z2); explicit stores, chained assignment, a Heap* local, single-clear release and `!p` tests are neutral or worse.
// ORIGINAL: 0x00635050 ?UNK2@TexHeap@@QAEHH@Z 0x00635050-0x00635370
// RECOVERY_BINDING: v1 {"evidence": ["task:texheap-owner", "Native634FB0fourwordinitialization;634FC0ignores635050statusandreturnsthis;635050arena/table/20byteHeapallocations;635370/6353C0/634FE0sharedmemberconsumers.", "historical source:src/unrecovered/00635050.cpp"], "reason": "Recover source-owned typed arena and Heap-pointer table, genuine constructor and borrowed-region Heap lifetimes; initializer returns the native receiver. Preserve allocation order and native omissions, without invented global ownership."}
// symbol    ?configure@TexHeap@@QAEHH@Z
// TRIED: MISMATCH #3 mov/push - the four-register prologue (ebx/ebp/esi/edi) the original uses for this heavily-inlined free/loop/alloc body is not reproduced by writing the four inlined cleanup sites as a shared macro; register pressure differs from the start.
int TexHeap::configure(int count) {
    release_allocations();
    count_ = count;
    // The same 32-bit count plus one feeds both allocations (0x6350B4).
    const uint32_t slots = count + 1u;
    capacity_ = slots << 16;
    base_ = static_cast<unsigned char *>(mem_get(capacity_));
    if (base_ == 0) {
        return 4;
    }
    blocks_ = static_cast<Heap **>(mem_get(slots * sizeof(Heap *)));
    if (blocks_ == 0) {
        if (base_ != 0) {
            free(base_);
        }
        base_ = 0;
        return 4;
    }
    blocks_[0] = static_cast<Heap *>(mem_get(sizeof(Heap)));
    if (blocks_[0] == 0) {
        // WORKAROUND(inline): with descriptor construction VC6 leaves a
        // shutdown call here. The image expands the cleanup at 0x635126.
        release_allocations();
        count_ = 0;
        capacity_ = 0;
        return 4;
    }
    // Actual address alignment, not an executable address or self offset.
    uintptr_t cursor = (reinterpret_cast<uintptr_t>(base_) & 0xffff0000) + 0x10000;
    new (blocks_[0]) Heap(*this, 0);
    blocks_[0]->err_flags_ = 1;
    blocks_[0]->base_ = base_;
    blocks_[0]->current_ = base_;
    blocks_[0]->base_size_ = cursor - reinterpret_cast<uintptr_t>(base_);
    blocks_[0]->free_size_ = blocks_[0]->base_size_;
    for (int index = 1; index < count; ++index) {
        blocks_[index] = static_cast<Heap *>(mem_get(sizeof(Heap)));
        if (blocks_[index] == 0) {
            shutdown();
            return 4;
        }
        new (blocks_[index]) Heap(*this, index);
        blocks_[index]->err_flags_ = 1;
        blocks_[index]->base_ = reinterpret_cast<void *>(cursor);
        blocks_[index]->current_ = reinterpret_cast<void *>(cursor);
        blocks_[index]->base_size_ = 0xffff;
        blocks_[index]->free_size_ = 0xffff;
        cursor += 0x10000;
    }
    // With count==0 the original overwrites (and leaks) descriptor zero.
    blocks_[count] = static_cast<Heap *>(mem_get(sizeof(Heap)));
    if (blocks_[count] == 0) {
        shutdown();
        return 4;
    }
    new (blocks_[count]) Heap(*this, count);
    blocks_[count]->err_flags_ = 1;
    blocks_[count]->base_ = reinterpret_cast<void *>(cursor);
    blocks_[count]->current_ = reinterpret_cast<void *>(cursor);
    blocks_[count]->base_size_ = capacity_ - cursor + reinterpret_cast<uintptr_t>(base_);
    blocks_[count]->free_size_ = capacity_ - cursor + reinterpret_cast<uintptr_t>(base_);
    return 0;
}

/*
Purpose: Hand out the first sheet-heap block whose free tail fits `size` and
         whose `current_` cursor is 64-KiB aligned (low 16 bits zero), returning
         the payload from Heap::get. The walk is get_mem's, with
         one more condition in the filter, and `Texture::extract` is its only
         caller - it takes the returned block as a borrowed texture rather
         than allocating fresh pixels.
// ORIGINAL: 0x00635370 ?get_tex_mem@TexHeap@@QAEHH@Z 0x00635370-0x006353BD BYTE_EXACT
// symbol    ?get_tex_mem@TexHeap@@QAEPAXH@Z
// size      77 bytes
// prototype int (__thiscall ?get_tex_mem@TexHeap@@QAEHH@Z)(TexHeap* this, int)
// callers   1   call targets   1
// kind      game
// flags     sp_ready;purged_ok
// calls     0x005D4680
Status: Promoted from src/recovered/units/00635370.cpp.
*/
void *TexHeap::get_tex_mem(int size) {
    if (base_ != 0) {
        for (int index = 0; index < static_cast<int>(count_ + 1u); ++index) {
            if ((reinterpret_cast<uintptr_t>(blocks_[index]->current_) & 0xffff) == 0 &&
                blocks_[index]->free_size_ >= size) {
                return blocks_[index]->get(size);
            }
        }
    }
    return 0;
}

/*
Purpose: Take `size` bytes of sheet memory: walk the heap's block table and
         allocate from the first block whose free tail is large enough.
// ORIGINAL: 0x006353C0 ?get_mem@TexHeap@@QAEHH@Z 0x006353C0-0x00635402 FILE BYTE_EXACT
// symbol    ?get_mem@TexHeap@@QAEPAXH@Z
// size      66 bytes
// prototype int (__thiscall ?get_mem@TexHeap@@QAEHH@Z)(#120* this, int)
// callers   1   call targets   1
// kind      game
// flags     sp_ready;purged_ok
// calls     0x005D4680
Status: Promoted 2026-08-29 from src/recovered/units/006353c0.cpp, which
measured MNEMONIC_ONLY against the opaque scaffold and carried no claim. The
`+0x10` read is the block Heap's `free_size_`; the allocation itself is
`Heap::get` (0x005D4680). `Sprite::extract` below is the one caller, and it
only reaches here when a caller passed a heap at all.
*/
void *TexHeap::get_mem(int size) {
    if (base_ != 0) {
        for (int index = 0; index < static_cast<int>(count_ + 1u); ++index) {
            if (blocks_[index]->free_size_ >= size) {
                return blocks_[index]->get(size);
            }
        }
    }
    return 0;
}

