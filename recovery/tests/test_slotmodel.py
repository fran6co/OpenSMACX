"""Controls for the frame-slot replay that the slot inverses depend on.

Pure Python: no compiler, no image bytes. `qsort_order` must be C2's
0x10750f58 quicksort (SLOTS.md, "Frame-slot reorder for large frames"):
middle element as pivot, Lomuto partition with only strictly greater keys
moved in front, not stable. `listing_rows` must read the text of a /FAsc
instruction whose bytes spill onto a second line (every disp32 frame access).
"""
import importlib.util
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
_spec = importlib.util.spec_from_file_location(
    "slotmodel", ROOT / "recovery/tools/analysis/vc6alloc/slotmodel.py")
slotmodel = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(slotmodel)


def _reference(recs, key):
    """SLOTS.md pseudo-code, written independently of slotmodel."""
    a = list(recs)

    def sort(lo, hi):
        if lo >= hi:
            return
        mid = (lo + hi) // 2
        a[lo], a[mid] = a[mid], a[lo]
        last = lo
        for j in range(lo + 1, hi + 1):
            if key(a[j]) > key(a[lo]):
                last += 1
                a[last], a[j] = a[j], a[last]
        a[lo], a[last] = a[last], a[lo]
        sort(lo, last - 1)
        sort(last + 1, hi)
    sort(0, len(a) - 1)
    return a


def test_qsort_order_descending_by_key():
    recs = [(k, i) for i, k in enumerate([3, 9, 1, 7, 7, 2, 9, 0])]
    out = slotmodel.qsort_order(recs, lambda r: r[0])
    assert [k for k, _ in out] == [9, 9, 7, 7, 3, 2, 1, 0]


def test_qsort_order_is_not_stable():
    # All keys equal: each pass swaps its middle element to the front as pivot
    # and moves nothing in front of it, then continues on the tail:
    # abcde -> c|bade -> ca|bde -> cad|be -> cadbe.
    recs = list("abcde")
    assert slotmodel.qsort_order(recs, lambda r: 0) == list("cadbe")


def test_qsort_order_matches_reference():
    import random
    rng = random.Random(1)
    for n in range(1, 40):
        recs = [(rng.choice([500, 1000, 1250, 1500, 2500]), i) for i in range(n)]
        key = lambda r: r[0]
        assert slotmodel.qsort_order(recs, key) == _reference(recs, key)


def test_density_key_truncates():
    assert slotmodel._key({"count": 7, "size": 4}) == 1750
    assert slotmodel._key({"count": 5, "size": 3}) == 1666
    assert slotmodel._key({"count": 3, "size": 0}) == 0


def test_listing_rows_reads_two_line_encodings(tmp_path):
    asm = tmp_path / "f.asm"
    asm.write_text(
        "?f@@YAXXZ PROC NEAR\r\n"
        "; 12   :     a = 0;\r\n"
        "  0001f\t89 45 80\t mov\t DWORD PTR _a$[ebp], eax\r\n"
        "  00022\t89 85 24 ff ff\r\n"
        "\tff\t\t mov\t DWORD PTR _b$[ebp], eax\r\n"
        "; 13   :     c = 1;\r\n"
        "  00028\tb8 01 00 00 00\t mov\t eax, 1\r\n"
        "?f@@YAXXZ ENDP\r\n")
    rows = slotmodel.listing_rows(str(asm), "?f@@YAXXZ")
    assert rows[0x1f] == ("mov\t DWORD PTR _a$[ebp], eax", 12)
    assert rows[0x22] == ("mov\t DWORD PTR _b$[ebp], eax", 12)
    assert rows[0x28] == ("mov\t eax, 1", 13)
