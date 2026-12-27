; CAVIAR_PART_S2A_CONTAINED.ASM - 16-bit colour, fully on screen;
; the smaller depth is in front.

        .386
        .model flat
        option casemap:none
        include caviar_selfmod.inc

; ORIGINAL: 0x00666440 sub_666440 0x00666440-0x00666989 BYTE_EXACT
; symbol    ?caviar_s2a_contained@@YAXHHHIPBEH@Z
; kind      game
draw_part   TEXTEQU <?caviar_s2a_contained@@YAXHHHIPBEH@Z>

; kind      game
; ORIGINAL: 0x00666989 sub_666989 0x00666989-0x00666A7D BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "source:src/caviar.cpp:vox_draw_scene copies descriptor slots 0/1/2, 3/4/5 and active ramp/palette before setup callback", "source:src/caviar.h:VoxRenderRecord::ramp_a_ptr_ is the per-record depth-row pointer table", "source:src/caviar_raster_kernels.inc:typed setup stages bind record depth rows, part inputs/output lanes, and shadow destination", "build/recovery/next-game-coverage-oct5/caviar-kernel-closure-oct6.md:original four setup call orders", "docs/recovery/ida9-functions.csv:shared helper 0x0066731C-0x00667375 remains a separate retained span on setup callback records"], "reason": "Replace this EXCLUDED S2d immediate-patch helper with a mapped typed setup operation. The four public setup callbacks preserve the pinned helper order; no executable-page writes are retained."}
; symbol    ?caviar_s2a_contained_patch@@YAXXZ
patch_part  TEXTEQU <?caviar_s2a_contained_patch@@YAXXZ>

jump_hidden TEXTEQU <jae>

        include caviar_part_2_contained.inc

        END
