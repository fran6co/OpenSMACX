# Handover

State on 2026-12-27, for whoever continues the work.

## Where it stands

The build is byte-identical to the original game (as shipped, with its copy protection patched out), and every function
is matched. What is left is making the source faithful: some of it still uses constructions that the original
programmers would not have written, kept because they produce the right code.

## What is left

1. **421 `WORKAROUND` marks:** 176 `decl`, 175 `inline`, 27 `volatile`, 22 `noinline`, 21 `type`. In 41 functions a
   fake call only spends VC6's inline budget. At least 15 marks only say that the original name is unknown.
2. **About 990 fields** with names like `field_14_`. Name them from how they are used. The long run in
   `game/setupwin.h` is probably arrays that were never typed.
3. **Filler** in `libs/uv/unrecovered/` stands in for library code that the original link dropped. It stays unless the
   real code turns up.
4. **Test suite:** the last whole run had 13 failures. Each was fixed or explained, but the whole suite has not been
   rerun since.

## Next steps

1. **`Net::choose_service`** is the closest. `ClassList::next_entry` in `libs/jackal/stringstruct.h` is too cheap. With
   `if (head_ == 0) return 0;`, the rest in an `else`, and the counter increment as its own statement, the function is
   exact without `picker_spend(0)`. No other function's code changes, but the order of compiler-made functions moves in
   some units. Something else in that header has to become simpler to balance it.
2. **Other helpers that look too cheap:** a dearer `offset_rect` (`libs/jackal/win.h`) fixes `Win::show`; a dearer
   `label_get`, `paren_on` or `table_text` fixes `editor_edit_veh`. Each breaks about 7 to 19 other functions.
3. **`fake_calls.py`** shows that many fake calls hide destructors of `Popup` members, such as `FlatButton` and
   `Scroll`, expanded one level too far. One right body there could free many functions together.
4. **Field names,** in batches, checking the build after each.

Already tried without success:

- respelling one function at a time, for the 41 functions with fake calls
- `search_rewrites.py 6 30`: 29 workarounds that change few instructions, none solved

## How to work

- `recovery/tools/README.md`, "Removing workarounds", lists the tools for this stage.
- `recovery/MATCHING_GUIDE.md` has the compiler rules. Section 2.5 matters most for headers: new or longer names in a
  shared header can move the whole link even when no code changes.
- For each commit, build, run `uv run python recovery/tools/target.py` (0 bytes may differ) and
  `uv run recover check-claims`. Run the full `recover check-matches` when annotations, symbols or the recovery tools
  change: the byte comparison cannot see a broken annotation.
- Keep steps small and never leave the build broken.
- `AGENTS.md` has the project rules. Game files, and anything derived from them, stay out of the repository.
