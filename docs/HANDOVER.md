# Handover

State on 2026-12-27, for whoever continues the work.

## Where it stands

The build is byte-identical to the original game (as shipped, with its copy protection patched out), and every function
is matched. What is left is making the source faithful: some of it still uses constructions that the original
programmers would not have written, kept because they produce the right code.

## What is left

1. **420 `WORKAROUND` marks:** 176 `decl`, 174 `inline`, 27 `volatile`, 22 `noinline`, 21 `type`. In 40 functions a
   fake call only spends VC6's inline budget. At least 15 marks only say that the original name is unknown.
2. **About 990 fields** with names like `field_14_`. Name them from how they are used. The long run in
   `game/setupwin.h` is probably arrays that were never typed.
3. **Filler** in `libs/uv/unrecovered/` stands in for library code that the original link dropped. It stays unless the
   real code turns up.
4. **Test suite:** the last whole run had 13 failures. Each was fixed or explained, but the whole suite has not been
   rerun since.

## Next steps

1. **`AlphaNet::pick_service`** is 9 rows off without its `pick_service_probe(0)`. It uses the same list as
   `Net::choose_service`, which a dearer `ClassList::next_entry` freed. The guide, section 2.5, "How to land a dearer
   header helper", describes the method.
2. **Other helpers that look too cheap:** a dearer `offset_rect` (`libs/jackal/win.h`) fixes `Win::show`; a dearer
   `label_get`, `paren_on` or `table_text` fixes `editor_edit_veh`. Each breaks about 7 to 19 other functions.
3. **`fake_calls.py`** shows that many fake calls hide destructors of `Popup` members, such as `FlatButton` and
   `Scroll`, expanded one level too far. One right body there could free many functions together.
4. **Field names,** in batches, checking the build after each.

Already tried without success:

- respelling one function at a time, for the 41 functions with fake calls
- `pick_service`: other spellings of `seek_pos`, `num` and `current_entry`, alone and up to three together
- `undo_each.py` after the `next_entry` change: no mark became unnecessary
- `search_rewrites.py 6 30`: 29 workarounds that change few instructions, none solved

## How to work

- `recovery/tools/README.md`, "Removing workarounds", lists the tools for this stage.
- `recovery/MATCHING_GUIDE.md` has the compiler rules. Section 2.5 matters most for headers: new or longer names in a
  shared header can move the whole link even when no code changes.
- For each commit, build, run `uv run python recovery/tools/target.py` (0 bytes may differ) and
  `uv run recover check-claims`. Run the full `recover check-matches` when annotations, symbols or the recovery tools
  change: the byte comparison cannot see a broken annotation.
- Set `XDG_RUNTIME_DIR` to an existing folder. Without it Wine can print an error that makes a compile fail.
- Keep steps small and never leave the build broken.
- `AGENTS.md` has the project rules. Game files, and anything derived from them, stay out of the repository.
