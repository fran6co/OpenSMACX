; CAVIAR_SELFMOD.INC - shared by the voxel renderers in _SELFMOD.
;
; The renderers keep the addresses of a draw in their own instructions. Before
; drawing, a patch routine writes them over the PATCHED ones. The linker makes
; the segment writable (/SECTION:_SELFMOD,ERW).
;
; Registers in the loops
;       esi, ebp, edx   x, y and depth of the voxel, 24.8. The packed loop
;                       keeps the pixel offset in ebp and fractions in ecx
;       edi             voxel stream
;       ecx             pixel
;       ebx             shade * 256 + colour, also the step to the next voxel
;       esp             shade table of a tree, voxels left of a flat run
;
; Voxel stream
;       A voxel is three bytes: step * 8 + high bits of the normal, low byte
;       of the normal, colour. In a tree the step after the last voxel of a
;       node is DELTAS when the part ends, more when a node follows.
;
; The names here are ours. The C++ side is caviar_state.c and caviar_scene.cpp.

PATCHED      EQU 1020304h           ; replaced before the code runs

; Flags of a draw.
ONE_PIXEL    EQU 1                  ; one pixel for each voxel, not 2 x 2
TREE         EQU 10h                ; nodes, not a flat run
DROP_LAST    EQU 20h                ; one voxel less than counted

; A tree node: octant mask, then these. Its voxels follow.
node_count   EQU 4                  ; voxels, less one
node_x       EQU 5                  ; offset, when node_code is no step
node_y       EQU 6
node_z       EQU 7
node_code    EQU 8                  ; low 5 bits: step; 80h: last node
NODE_SIZE    EQU 9

DELTAS       EQU 1Ah                ; steps to a neighbour voxel

; ------------------------------------------------------------ this draw's data

EXTERNDEF ?vox_projection_selected_angle_@@3PBEB:DWORD
EXTERNDEF ?vox_setup_depth_buffer_@@3PAXA:DWORD
EXTERNDEF ?vox_setup_colour_buffer_@@3PAXA:DWORD
EXTERNDEF ?vox_setup_shadow_buffer_@@3PAXA:DWORD
EXTERNDEF ?vox_setup_colour_row_step_@@3IA:DWORD
EXTERNDEF ?vox_setup_depth_row_step_@@3IA:DWORD
EXTERNDEF ?vox_setup_shadow_row_step_@@3IA:DWORD
EXTERNDEF ?vox_active_colour_table_@@3PAXA:DWORD
EXTERNDEF _active_ramp_b:DWORD
EXTERNDEF _vox_octant_mask_:DWORD

shade_row        TEXTEQU <?vox_projection_selected_angle_@@3PBEB>  ; shade of each normal
depth_buffer     TEXTEQU <?vox_setup_depth_buffer_@@3PAXA>
colour_buffer    TEXTEQU <?vox_setup_colour_buffer_@@3PAXA>
shadow_buffer    TEXTEQU <?vox_setup_shadow_buffer_@@3PAXA>
colour_row_step  TEXTEQU <?vox_setup_colour_row_step_@@3IA>
depth_row_step   TEXTEQU <?vox_setup_depth_row_step_@@3IA>
shadow_row_step  TEXTEQU <?vox_setup_shadow_row_step_@@3IA>
colour_table     TEXTEQU <?vox_active_colour_table_@@3PAXA>
pixel_rows       TEXTEQU <_active_ramp_b>        ; offset of each row
octant_mask      TEXTEQU <_vox_octant_mask_>     ; nodes that face the viewer

; ------------------------------------------------------- projection and scratch

EXTERNDEF _kernel_window:BYTE
EXTERNDEF _caviar_callbacks:BYTE
EXTERNDEF _clip_bottom_:DWORD
EXTERNDEF _vox_clip_left:DWORD
EXTERNDEF _vox_right_bound_doubled:DWORD

; Screen movement of each step, 16 bytes apart: x, y, depth.
delta_x          EQU _kernel_window
delta_y          EQU _kernel_window + 4
delta_z          EQU _kernel_window + 8

; The same, packed for the loops that carry the fractions in one register.
packed_xy        EQU _caviar_callbacks + 20h
packed_offset    EQU _caviar_callbacks + 24h
packed_z         EQU _caviar_callbacks + 28h

; Rotation of a node offset: rot_<screen axis>_<voxel axis>.
rot_y_z          EQU <dword ptr [_kernel_window + 1A0h]>
rot_y_y          EQU <dword ptr [_kernel_window + 1A4h]>
rot_y_x          EQU <dword ptr [_kernel_window + 1A8h]>
rot_x_z          EQU <dword ptr [_kernel_window + 1ACh]>
rot_x_y          EQU <dword ptr [_kernel_window + 1B0h]>
rot_x_x          EQU <dword ptr [_kernel_window + 1B4h]>
rot_z_z          EQU <dword ptr [_kernel_window + 1BCh]>
rot_z_y          EQU <dword ptr [_kernel_window + 1C0h]>
rot_z_x          EQU <dword ptr [_kernel_window + 1C4h]>

depth_to_colour  EQU <dword ptr [_kernel_window + 1B8h]>  ; colour less depth buffer
depth_rows       EQU <dword ptr [_kernel_window + 1D8h]>  ; address of each row
shadow_colour    EQU <byte ptr [_kernel_window + 1DCh]>
saved_esp        EQU <dword ptr [_kernel_window + 1D4h]>
fpu_int          EQU <dword ptr [_kernel_window + 1E0h]>

; The part's own position, for the rotated offsets.
origin_x         EQU <dword ptr [_caviar_callbacks + 1C4h]>
origin_y         EQU <dword ptr [_caviar_callbacks + 1C8h]>
origin_z         EQU <dword ptr [_caviar_callbacks + 1CCh]>

; The clip rectangle. 2 is for the 16-bit loops, which count x in bytes.
clip_left          EQU <dword ptr [_kernel_window + 1C8h]>
clip_top           EQU <dword ptr [_kernel_window + 1E4h]>
clip_top_less_1    EQU <dword ptr [_kernel_window + 1CCh]>
clip_right         EQU <dword ptr [_kernel_window + 1D0h]>
clip_left2         EQU <dword ptr [_caviar_callbacks + 1D0h]>
clip_left2_less_2  EQU <dword ptr [_caviar_callbacks + 1C0h]>
clip_right2        TEXTEQU <_vox_right_bound_doubled>
clip_bottom        TEXTEQU <_clip_bottom_>
clip_left_less_1   TEXTEQU <_vox_clip_left>

; --------------------------------------------------------------------- macros

; Place the voxel at the rotated offset of the node at edi, less the step that
; the loop adds first. Leaves ebx 0 and edi behind the node.
rotate_offset MACRO
        movsx eax, byte ptr [edi + node_x]
        mov fpu_int, eax
        fild fpu_int
        movsx eax, byte ptr [edi + node_y]
        mov fpu_int, eax
        fild fpu_int
        movsx eax, byte ptr [edi + node_z]
        mov fpu_int, eax
        fild fpu_int
        fld st(0)
        fmul rot_x_z
        add edi, NODE_SIZE
        fld st(2)
        fmul rot_x_y
        xor ebx, ebx
        faddp st(1), st
        fld st(3)
        fmul rot_x_x
        faddp st(1), st
        fistp fpu_int
        fld st(0)
        fmul rot_y_z
        mov esi, origin_x
        fld st(2)
        fmul rot_y_y
        add esi, fpu_int
        faddp st(1), st
        fld st(3)
        fmul rot_y_x
        sub esi, dword ptr [delta_x]
        faddp st(1), st
        fistp fpu_int
        fld st(0)
        fmul rot_z_z
        mov ebp, origin_y
        fld st(2)
        fmul rot_z_y
        mov edx, origin_z
        add ebp, fpu_int
        faddp st(1), st
        fld st(3)
        fmul rot_z_x
        sub ebp, dword ptr [delta_y]
        faddp st(1), st
        fistp fpu_int
        sub edx, dword ptr [delta_z]
        fstp st(0)
        fstp st(0)
        fstp st(0)
        add edx, fpu_int
ENDM

; The same for a shadow, which has no depth.
rotate_shadow_offset MACRO
        movsx eax, byte ptr [edi + node_x]
        mov fpu_int, eax
        fild fpu_int
        movsx eax, byte ptr [edi + node_y]
        mov fpu_int, eax
        fild fpu_int
        movsx eax, byte ptr [edi + node_z]
        mov fpu_int, eax
        fild fpu_int
        fld st(0)
        fmul rot_x_z
        add edi, NODE_SIZE
        fld st(2)
        fmul rot_x_y
        xor ebx, ebx
        faddp st(1), st
        fld st(3)
        fmul rot_x_x
        faddp st(1), st
        fistp fpu_int
        fld st(0)
        fmul rot_y_z
        mov esi, origin_x
        fld st(2)
        fmul rot_y_y
        add esi, fpu_int
        faddp st(1), st
        fld st(3)
        fmul rot_y_x
        sub esi, dword ptr [delta_x]
        faddp st(1), st
        fistp fpu_int
        mov ebp, origin_y
        add ebp, fpu_int
        fstp st(0)
        fstp st(0)
        fstp st(0)
ENDM

; Draw a pixel if it is in front: depth in dx, colour in al or ax. The module
; defines jump_hidden. `name`_test, _depth and _pixel are there to be patched.
plot8 MACRO name, pixel
        LOCAL hidden
name&_test::
        cmp dx, word ptr [pixel*2 + PATCHED]
        jump_hidden hidden
name&_depth::
        mov word ptr [pixel*2 + PATCHED], dx
name&_pixel::
        mov byte ptr [pixel + PATCHED], al
hidden:
ENDM

plot16 MACRO name, pixel
        LOCAL hidden
name&_test::
        cmp dx, word ptr [pixel*2 + PATCHED]
        jump_hidden hidden
name&_depth::
        mov word ptr [pixel*2 + PATCHED], dx
name&_pixel::
        mov word ptr [pixel*2 + PATCHED], ax
hidden:
ENDM

; With the address in the depth buffer in ecx.
plot16_at MACRO name, offs
        LOCAL hidden
        cmp dx, word ptr [ecx + offs]
        jump_hidden hidden
        mov word ptr [ecx + offs], dx
name&_pixel::
        mov word ptr [ecx + PATCHED], ax
hidden:
ENDM

; The same, on the next row.
plot16_below MACRO name
        LOCAL hidden
name&_test::
        cmp dx, word ptr [ecx + PATCHED]
        jump_hidden hidden
name&_depth::
        mov word ptr [ecx + PATCHED], dx
name&_pixel::
        mov word ptr [ecx + PATCHED], ax
hidden:
ENDM

; Write eax into instructions, `offs` bytes in, where their address is.
patch MACRO offs, places:VARARG
        FOR place, <places>
        mov dword ptr [place + offs], eax
        ENDM
ENDM
