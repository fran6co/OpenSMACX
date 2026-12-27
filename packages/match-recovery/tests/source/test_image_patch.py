"""Declared post-link image patches (`RECOVERY_IMAGE_PATCH`).

Hermetic: listings are built from bytes and the image side is supplied by a
patched `original_asm`, so no compiler or pinned image is needed.
"""

import pytest

from match_recovery.source.image_patch import (ImagePatch, parse_image_patches,
                                                patches_for_spans)

BASE = 0x00401000
# push esi; mov esi, ecx; push 0; push 0; mov ecx, esi; call rel32; pop esi; ret
PREFIX_CODE = bytes.fromhex("56" "8BF1")
CALL = bytes.fromhex("6A00" "6A00" "8BCE" "E800000000")       # 11 bytes at +3
SUFFIX_CODE = bytes.fromhex("5E" "C3")
PATCH_START, PATCH_END = BASE + 3, BASE + 3 + len(CALL)
IMAGE = PREFIX_CODE + b"\x90" * len(CALL) + SUFFIX_CODE
def source(*declarations, span_end=BASE + len(IMAGE)):
    return ("".join(f"// RECOVERY_IMAGE_PATCH: v1 {text}\n" for text in declarations)
            + f"// ORIGINAL: 0x{BASE:08X} ?f@C@@QAEXXZ 0x{BASE:08X}-0x{span_end:08X}\n"
            "void C::f() {\n}\n")


# ---------------------------------------------------------------- grammar

def test_parse_both_forms_in_address_order():
    text = ("  // RECOVERY_IMAGE_PATCH: v1 0x0061874B 0x00618763 nop-jmp 0x0061875D 0x00618873\n"
            "// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x0060054E nop\n")
    nop, jump = parse_image_patches(text)
    assert (nop.start, nop.end, nop.form, nop.line) == (0x600545, 0x60054E, "nop", 2)
    assert nop.expected == b"\x90" * 9
    assert jump.expected == (b"\x90" * 18 + b"\xE9" + (0x618873 - 0x618762).to_bytes(4, "little")
                             + b"\x90")
    assert jump.describe() == "0x0061874B-0x00618763 nop-jmp 0x0061875D 0x00618873"


@pytest.mark.parametrize("line", [
    "// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x0060054E",
    "// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x0060054E nops",
    "// RECOVERY_IMAGE_PATCH: v2 0x00600545 0x0060054E nop",
    "// RECOVERY_IMAGE_PATCH: v1 0x600545 0x60054E nop",
    "// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x0060054E nop trailing",
    "// RECOVERY_IMAGE_PATCH: v1 0x0060054E 0x00600545 nop",
    "// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x00600545 nop",
    # The five-byte jump must lie inside the span.
    "// RECOVERY_IMAGE_PATCH: v1 0x0061874B 0x00618763 nop-jmp 0x0061875F 0x00618873",
    "// RECOVERY_IMAGE_PATCH: v1 0x0061874B 0x00618763 nop-jmp 0x00618740 0x00618873",
])
def test_malformed_declarations_refuse(line):
    with pytest.raises(ValueError, match="image patch"):
        parse_image_patches(line + "\n")


def test_overlapping_declarations_refuse():
    with pytest.raises(ValueError, match="overlap"):
        parse_image_patches("// RECOVERY_IMAGE_PATCH: v1 0x00600545 0x0060054E nop\n"
                            "// RECOVERY_IMAGE_PATCH: v1 0x0060054D 0x00600550 nop\n")


def test_patch_crossing_a_mapped_span_boundary_refuses():
    patch = ImagePatch(0x401006, 0x40100A, "nop", 1)
    assert patches_for_spans((patch,), ((0x401000, 0x401010),)) == (patch,)
    assert patches_for_spans((patch,), ((0x402000, 0x402010),)) == ()
    with pytest.raises(ValueError, match="crosses the boundary"):
        patches_for_spans((patch,), ((0x401000, 0x401008),))


# ------------------------------------------------------------- comparison
