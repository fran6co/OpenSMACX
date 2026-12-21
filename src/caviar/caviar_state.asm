; Common renderer storage shared by the loader, geometry and assembly kernels.
; The original range falls between ordinary CRT BSS and the first CRT common.
; Keeping definitions in the detector and rasterizer pulls both code members
; into the link before Cursor on data references alone. This separate member
; is inferred. ML emits COMM records in reverse declaration order.
; Types and original bindings live in caviar_cpu.cpp and caviar_raster.cpp.
; Internal grouping of the projection fields remains provisional.

.386
.model flat
option casemap:none

COMM ?vox_clip_left_minus_one_@@3HA:DWORD
COMM ?vox_clip_bottom_@@3HA:DWORD
COMM ?CaviarOutputMessageWindow@@3UCaviarOutputMessageWindowCandidate@@A:BYTE:736
COMM ?vox_unk_9c0b78@@3IA:DWORD
COMM ?vox_projection_octant_mask_@@3HA:DWORD
COMM ?vox_cpu_vendor@@3EA:BYTE
COMM ?CaviarSceneProjectionScratch@@3UCaviarSceneProjectionScratchCandidate@@A:BYTE:164
COMM ?vox_projection_prepared_@@3HA:DWORD
COMM ?vox_projection_render_stage_@@3HA:DWORD
COMM ?vox_projection_matrix_@@3UVOX_Matrix@@A:BYTE:36
COMM ?CaviarProjectionScaledMatrix@@3PAMA:BYTE:36
COMM ?vox_projection_component_@@3PAHA:BYTE:12
COMM ?CaviarProjectionDirectionCandidate@@3UVOX_Vect@@A:BYTE:12
COMM ?CaviarFixedPointProjection@@3UCaviarFixedPointProjectionMatrix@@A:BYTE:24
COMM ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A:BYTE:512
COMM ?vox_user_chunk@@3P6ADHPAUCvrRecord@@PAUCvrChunkHeader@@@ZA:DWORD
COMM ?CaviarVoxelAlgoFlag@@3EA:BYTE
COMM ?vox_active_ramp_b_@@3PBHB:DWORD
COMM ?vox_clip_right_doubled_@@3HA:DWORD
END
