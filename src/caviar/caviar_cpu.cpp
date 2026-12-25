#include "caviar_cpu.h"
#include <stdint.h>

// CPUID vendor words in EBX/EDX/ECX order: "GenuineIntel", "AuthenticAMD".
// The two 12-byte strings are adjacent in .data with no terminators.
// RECOVERY_OBJECT: v1 0x00698DD8 ?vox_vendor_intel@@3PAKA
unsigned long vox_vendor_intel[3] = {0x756e6547, 0x49656e69, 0x6c65746e};
// RECOVERY_OBJECT: v1 0x00698DE4 ?vox_vendor_amd@@3PAKA
unsigned long vox_vendor_amd[3] = {0x68747541, 0x69746e65, 0x444d4163};

// ORIGINAL: 0x0063E860 sub_63e860 0x0063E860-0x0063E94E FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned0x63E860-0x63E94E preserves EAX/EBX/ECX/EDX/ESI/EDI; AC and ID full-word comparison gates, ordered output stores, signed leaf0 limit, vendor words, base-family/MMX ranks and no final flags restoration.", "Pinned0x639330 ignores incoming EAX after the call and reads rank9C0830. Full indirect caller and final condition-flag effects remain obligations; no new matching or acceptance claim.", "task:caviar-cpu-probe-oct11; preserve original identity/spans and historical VC6 limitation as seed evidence, not a reason to retain rank1 fallback."], "reason": "Recover the original CPU flags and CPUID classification in its register-preserving intrinsic owner, sharing genuine byte storage with preferences and renderer consumers."}
// symbol    ?vox_detect_cpu@@YAXXZ
// Hand-written asm: pushfd/popfd AC and ID toggling plus cpuid, saving
// eax..edi around a manual ebp frame; flags are left with ID toggled.
__declspec(naked) void vox_detect_cpu() {
    __asm {
        push ebp
        mov ebp, esp
        push eax
        push ebx
        push ecx
        push edx
        push esi
        push edi
        pushfd
        pop eax
        mov ecx, eax
        xor eax, 0x40000
        push eax
        popfd
        pushfd
        pop eax
        xor eax, ecx
        mov byte ptr [g_vox_renderer_rank], 0
        mov byte ptr [cpu_maker_], 0
        je cpu_done
        push ecx
        popfd
        mov byte ptr [g_vox_renderer_rank], 1
        mov eax, ecx
        xor eax, 0x200000
        push eax
        popfd
        pushfd
        pop eax
        xor eax, ecx
        je cpu_done
        mov eax, 0
        cpuid
        cmp dword ptr [vox_vendor_intel], ebx
        jne cpu_not_intel
        cmp dword ptr [vox_vendor_intel+4], edx
        jne cpu_not_intel
        cmp dword ptr [vox_vendor_intel+8], ecx
        jne cpu_not_intel
        mov byte ptr [cpu_maker_], 1
        jmp cpu_check_family
cpu_not_intel:
        cmp dword ptr [vox_vendor_amd], ebx
        jne cpu_check_family
        cmp dword ptr [vox_vendor_amd+4], edx
        jne cpu_check_family
        cmp dword ptr [vox_vendor_amd+8], ecx
        jne cpu_check_family
        mov byte ptr [cpu_maker_], 2
cpu_check_family:
        cmp eax, 1
        jl cpu_done
        mov eax, 1
        cpuid
        shr eax, 8
        and eax, 0xf
        cmp eax, 5
        je cpu_family_5
        cmp eax, 6
        je cpu_family_6
        mov byte ptr [g_vox_renderer_rank], 0
        jmp cpu_done
cpu_family_5:
        test edx, 0x800000
        jne cpu_family_5_mmx
        mov byte ptr [g_vox_renderer_rank], 2
        jmp cpu_done
cpu_family_5_mmx:
        mov byte ptr [g_vox_renderer_rank], 3
        jmp cpu_done
cpu_family_6:
        test edx, 0x800000
        jne cpu_family_6_mmx
        mov byte ptr [g_vox_renderer_rank], 4
        jmp cpu_done
cpu_family_6_mmx:
        mov byte ptr [g_vox_renderer_rank], 5
cpu_done:
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        pop eax
        pop ebp
        ret
    }
}
