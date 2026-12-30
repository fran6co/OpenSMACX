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
#include "stdafx.h"
#include "general.h"
#include "basepop.h"
#include <vfw.h>

// FilefindPath follows MCIVideo's storage. The next code and data
// contributions are the string helpers and StringTemp.

// RECOVERY_IMPORT: v1 __imp__FindClose@4 KERNEL32.dll name:FindClose
// RECOVERY_IMPORT: v1 __imp__FindFirstFileA@8 KERNEL32.dll name:FindFirstFileA
// Source-owned Filefind storage; original last_path immediates identify
// &FilefindPath.last_path at 0x009B8198 + 0x200, not a pointer variable.
// RECOVERY_OBJECT: v1 0x009B8198 ?FilefindPath@@3UFilefind@@A
Filefind FilefindPath;  // 0x009B8198

/*
Purpose: Get the drive letter of the CD path.
// ORIGINAL: 0x006003A0 ?filefind_cd_drive_letter@@YAPADXZ 0x006003A0-0x006003A8 BYTE_EXACT
// symbol    ?filefind_cd_drive_letter@@YAHXZ
// size      8 bytes
// prototype 
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: CD drive letter
Status: Complete
*/
// INT, NOT CHAR, and the two instructions say which: the image is
// `movsx eax, byte ptr [0x9b8198]`, a sign extension to a full register.
// Returning `char` compiles `mov al, [X]` and leaves the rest of eax alone.
// The catalogued name spells the return `PAD` - a `char *` - which the body
// contradicts twice over.
int __cdecl filefind_cd_drive_letter() { return FilefindPath.cd_path[0]; }

/*
Purpose: Set an alternative path for the Filefind checks.
// ORIGINAL: 0x006003B0 ?filefind_set_alternate@@YAXPAD@Z 0x006003B0-0x006003F6 BYTE_EXACT
// symbol    ?filefind_set_alternative@@YAXPBD@Z
// size      70 bytes
// prototype 
// callers   3   call targets   2
// kind      game
// flags     sp_ready;purged_ok
// calls     0x00645470 0x00645DD0
Return Value: n/a
Status: Complete
*/
void __cdecl filefind_set_alternative(LPCSTR path) {
    FilefindPath.alt_path[0] = 0;
    if (path) {
        // Plain `strcat`, not `strcat_s`: the image calls 0x645470 at both
        // sites, and the `_s` spelling reaches `strcat` through the inline in
        // vc6_compat.h, which the optimiser then folds in WITH strcat's own
        // `repne scasb` + `rep movsd` block expansion. Naming `strcat`
        // directly keeps it a real call - the same idiom as the sibling
        // `filefind_init` and `Font::init`.
        if (!strchr(path, ':') && path[0] != '\\') {
            strcat(FilefindPath.alt_path, FilefindPath.exe_dir);
        }
        strcat(FilefindPath.alt_path, path);
    }
}

// Does nothing: three reads of three bytes each in VC6.
// WORKAROUND(inline): holds the place of a call that was overwritten in the shipped image (RECOVERY_IMAGE_PATCH below).
static inline void skip_nine_bytes(const volatile int *readable) {
    (void)readable[1];
    (void)readable[2];
    (void)readable[3];
}

/*
Purpose: Initialize the Filefind global along with a CD check if there isn't a complete install. 
         Optimized logic since most installs will be on a HDD making the CD check less important.
// The image's nine 0x90 bytes at 0x600545..0x60054D are a post-link patch
// over `popup->exec(0, 0)`: a nop run is not something VC6 emits mid-body,
// it is exactly the length of that call sequence, it sits between
// BasePop::start's result test and the read of the popup's +0x3100 response
// that only exec sets, the catalogue's call list for this function still
// names BasePop::exec 0x00602600 (see `calls` below) although no call to it
// remains in the image, and SMAC's terran.exe has the same nine nops at the
// same point of its separately compiled copy.
// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x0060054E nop
// ORIGINAL: 0x00600400 ?filefind_init@@YAHPADH@Z 0x00600400-0x006005C5 BYTE_EXACT
// LEVER: `strcat`/plain `[0]=0` clears in place of the bounded
//        `strcpy_s`/`strcat_s` forms, matching the sibling
//        `filefind_get`'s own documented idiom - mechanical, does not
//        close the gap alone (see TRIED).
// LEVER: THE PREVIOUS BODY WAS WRONG, NOT JUST DIFFERENTLY SPELLED - a
//        `DEFECTS THAT ARE NOT MATCHING DEFECTS` case. Read raw byte-for-byte
//        (no earlier "is_complete -> return 0" early exit, no HDD
//        FindFirstFileA/FindClose pre-check before the CD scan - neither
//        exists in the shipped bytes at all) and cross-checked against the
//        PE import table (`669140`=GetDriveTypeA, `6690e0`=FindFirstFileA
//        cached in ebp for the loop, `6690e4`=GetCurrentDirectoryA,
//        `66911c`=FindClose, `669114`=SetCurrentDirectoryA - none of which
//        is "MessageBox-shaped") and the four .rdata string constants at
//        `696ea0`/`696ea4`/`696ea8`/`696eb8` ("\\", "A:\\", "FILEFIND_NOCD",
//        "jackal"). `edi` is not a "JACKAL_CLASS": it is a `BasePop *`
//        obtained through the SAME `PopupAllocHook` slot `BasePop::init_class`
//        already uses (0x00696ECC), and the "message-box interaction" is a
//        real call to `BasePop::start` (0x00601BF0) followed by the object's
//        own vtable[0] scalar-deleting-destructor call
//        (`??_GBasePop@@UAEPAXI@Z`, now compiler-generated in
//        `game/basepop.cpp`), dispatched here the same way `sound.cpp`
//        dispatches slot 0 - through
//        `vtable_method`, not by name, because the call site is an indirect
//        `call dword ptr [edx]`). `is_complete` is read only ONCE, after the
//        26-drive scan comes up empty, to decide whether to show that popup
//        at all - not as an up-front bypass. `field_3100_` (already a named
//        BasePop member) is the popup's own response code: 1 means Retry
//        (loop back to rescan, `jmp` target is BEFORE the `root_path` reset,
//        which an outer `for(;;)` with `continue` reproduces), anything else
//        falls out of the loop.
// TRIED (2026-09-03): `char root_path[8]` instead of `[5]` - the image's
//        frame is 0x24c against this tree's 0x248, four bytes, and a
//        char-array size was the cheapest candidate. The compiled frame does
//        not move (VC6 was already rounding the 5-byte array up), so the
//        missing four bytes are a separate 4-byte local the image declares
//        and this body does not; reverted to [5]. Frame measured after the
//        edit, 84/154 unchanged.
// TRIED: not yet byte-exact - the corrected control flow compiles and
//        reproduces the image's calls in the image's order, but the exact
//        local-buffer layout (there are at least three untyped stack
//        buffers in the image's 0x24c frame: `root_path`/"A:\\" pattern,
//        the WIN32_FIND_DATA, and a saved copy of `exe_dir` taken before the
//        trailing backslash is appended, used only much later by
//        `SetCurrentDirectoryA`) is approximate, so the frame size and
//        instruction count still diverge. Recorded as MISMATCH, not
//        NO_COMPILE - this is real progress over the previous body, which
//        called none of `BasePop::start`, `PopupAllocHook`, or the deleting
//        destructor at all.
// symbol    ?filefind_init@@YAHPBDH@Z
// size      453 bytes
// prototype
// callers   1   call targets   3
// kind      game
// flags     sp_ready;purged_ok
// calls     0x00601BF0 0x00602600 0x00645470
// indirect  0x0060042D 0x00600479 0x006004C7 0x00600509 0x00600560 0x0060056C 0x0060057C 0x006005A1 0x006005B6
Return Value: No errors (0) otherwise error
Status: WIP
*/
int __cdecl filefind_init(LPCSTR file_check, BOOL is_complete) {
    if (!file_check) {
        return 16; // error, file_check shouldn't be NULL
    }
    // THE PRE-sprintf IDIOM, same as `filefind_get` immediately below:
    // `strcat`/plain assignment, no bounded forms - the image has no
    // bounds check anywhere in this function.
    FilefindPath.alt_path[0] = 0;

    // SAME HOOK AS `BasePop::init_class` (basepop.cpp): the image reaches
    // the popup allocator through the pointer at 0x00696ECC rather than by
    // name. The BasePop library owns the real `PopupAllocHook` global;
    // calling it directly is the image's single memory-indirect.
    BasePop *const popup = PopupAllocHook();
    if (!popup) {
        return 4;
    }

    FilefindPath.relative_path[0] = 0;
    strcat(FilefindPath.relative_path, file_check);

    FilefindPath.cd_path[0] = 0;
    FilefindPath.exe_dir[0] = 0;
    FilefindPath.last_path[0] = 0;
    GetCurrentDirectoryA(256, FilefindPath.exe_dir);
    char saved_dir[256];
    saved_dir[0] = 0;
    strcat(saved_dir, FilefindPath.exe_dir);
    strcat(FilefindPath.exe_dir, "\\");

    char root_path[12];
    WIN32_FIND_DATAA find_file_data;
    HANDLE file_found;
    for (;;) {
        root_path[0] = 0;
        strcat(root_path, "A:\\");
        for (int i = 0; i < 26; i++) {
            if (GetDriveTypeA(root_path) == DRIVE_CDROM) {
                // problem if drive was disconnected
                FilefindPath.last_path[0] = 0;
                strcat(FilefindPath.last_path, root_path);
                strcat(FilefindPath.last_path, file_check);
                file_found = FindFirstFileA(FilefindPath.last_path, &find_file_data);
                if (file_found != INVALID_HANDLE_VALUE) {
                    FindClose(file_found);
                    strcat(FilefindPath.cd_path, root_path);
                    SetCurrentDirectoryA(saved_dir);
                    delete popup;
                    return 0;
                }
            }
            root_path[0]++;
        }
        if (is_complete) {
            delete popup;
            return 0;
        }
        // send FILEFIND_NOCD message -> if doesn't exist (removed from jackal.txt) -> exit
        const int response = popup->start("jackal", "FILEFIND_NOCD", -1, 0, 0, 0);
        if (response) {
            delete popup;
            return response;
        }
        // The popup's own input state is independent of start's return.
        // The shipped image has nine 0x90 bytes at 0x600545..0x60054D in
        // place of this call (RECOVERY_IMAGE_PATCH above): it was patched
        // after linking so the NOCD popup is never run modally. The
        // original source surely had `popup->exec(0, 0)`, nine bytes as
        // `push ebx; push ebx; mov ecx, edi; call`. No build shows the popup.
        skip_nine_bytes((const volatile int *)popup);
        switch (popup->input_poll_state()) {
        case 1:
            // if user response is to retry -> loop around again
            continue;
        }
        // if user response is "ok", exit loop
        SetCurrentDirectoryA(saved_dir);
        delete popup;
        return 0;
    }
}

/*
Purpose: Check to see if the specified file can be found at some other path.
// ORIGINAL: 0x006005D0 ?filefind_get@@YAHPAD@Z 0x006005D0-0x00600753 BYTE_EXACT
// symbol    ?filefind_get@@YAPADPBD@Z
// size      387 bytes
// prototype 
// callers   7   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00645470
// indirect  0x00600626 0x0060062F 0x0060068F 0x00600694 0x006006D9 0x006006DE 0x0060072C 0x00600734
Return Value: File path string or NULL if not found
Status: Complete
*/
LPSTR __cdecl filefind_get(LPCSTR file_name) {
    // STRCAT, NOT STRCPY_S, and a copy is `dst[0] = 0` followed by one: the
    // image pushes two arguments and clears the first byte itself -
    // `mov byte ptr [0x9b8398], 0` then `call strcat` with `add esp, 8`.
    // The bounded forms push three and cost the `add esp, 0xc` beside them.
    // There is no bounds check in the shipped code and adding one here makes
    // a different program.
    if (!file_name) {
        return 0;
    }
    if (file_name == FilefindPath.last_path) {
        return FilefindPath.last_path;
    }
    WIN32_FIND_DATAA find_file_data;
    HANDLE file_found;
    if (file_name[1] == ':') {
        FilefindPath.last_path[0] = 0;
        strcat(FilefindPath.last_path, file_name);
        file_found = FindFirstFileA(FilefindPath.last_path, &find_file_data);
        FindClose(file_found);
        return (file_found != INVALID_HANDLE_VALUE) ? FilefindPath.last_path : 0;
    }
    if (FilefindPath.alt_path[0]) {
        FilefindPath.last_path[0] = 0;
        strcat(FilefindPath.last_path, FilefindPath.alt_path);
        strcat(FilefindPath.last_path, file_name);
        file_found = FindFirstFileA(FilefindPath.last_path, &find_file_data);
        FindClose(file_found);
        if (file_found != INVALID_HANDLE_VALUE) {
            return FilefindPath.last_path;
        }
    }
    FilefindPath.last_path[0] = 0;
        strcat(FilefindPath.last_path, FilefindPath.exe_dir);
    strcat(FilefindPath.last_path, file_name);
    file_found = FindFirstFileA(FilefindPath.last_path, &find_file_data);
    FindClose(file_found);
    if (file_found != INVALID_HANDLE_VALUE) {
        return FilefindPath.last_path;
    }
    if (FilefindPath.cd_path[0]) {
        FilefindPath.last_path[0] = 0;
        strcat(FilefindPath.last_path, FilefindPath.cd_path);
        strcat(FilefindPath.last_path, file_name);
        file_found = FindFirstFileA(FilefindPath.last_path, &find_file_data);
        // THIS BLOCK CLOSES ONLY ON SUCCESS, unlike the three above it: the
        // image tests first - `cmp eax, -1; je` at 0x0060072E - and calls
        // FindClose after the branch. A failed FindFirstFileA hands back
        // INVALID_HANDLE_VALUE, so there is nothing to leak; the asymmetry
        // is in the shipped bytes and closing here unconditionally costs an
        // instruction and moves the epilogue.
        if (file_found != INVALID_HANDLE_VALUE) {
            FindClose(file_found);
            return FilefindPath.last_path;
        }
    }
    return 0;
}
