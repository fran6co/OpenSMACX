# The source map: the source is the single record of the decompilation

The decompilation is tracked in exactly one place: the source tree. Every
piece of the binary the project maps carries a source annotation naming its
original identity and spans. Compiling bodies normally live in `.cpp` files;
explicit pending identities may live in configured, non-built interface files.
Current matching is measured, not inferred from an annotation's presence.

New annotations carry original entry identity, a name interpretation and explicit
image spans. The older catalogue also carries prototypes, callers, kind/flags and
call-site facts imported from IDA. Those are seed evidence, not fresh measurements
or a requirement to persist every reproducible observation. C++ declarations own
the current source structure; explicit binding rationale preserves non-derivable
evidence beside the original mapping.

A catalogue's decorated C++ name is a retained analysis identity, not automatic
proof of an original declaration. The pinned executable is stripped; establish
symbol provenance separately through an actual export, matching debug artifact,
or verified dependency. For example, a catalogued `H` return decoration does not
prove `int`, and EAX left by a final call does not prove a returned value.
Inspect caller use, table relationships and complete control paths. Keep the
historical identity intact, record a corrected current emitted symbol through
the native writer, and state remaining nominal-type uncertainty in the binding.

Reader/writer: `match_recovery.source`, installed with `match-recovery`.
Portable tests: `uv run pytest packages/match-recovery/tests`; whole-source and
build controls: `uv run pytest recovery/tests`. `recover check` owns the configured
whole-project gate; `recover measure` owns diagnostics and
`recover record` owns production claim stamping. The active task and
structural-migration workflow is `recovery/WORKFLOW.md`, not this format reference.

## Source-role rationale

An optional source-owned role rationale is written on its own comment line
immediately before an `ORIGINAL` marker:

```cpp
// RECOVERY_ROLE: SCAFFOLD compiler adjustor only; delegates to the real owner
// ORIGINAL: 0x00401234 ?adjust@@YAXXZ 0x00401234-0x00401238
// RECOVERY_BINDING: v1 {"reason":"...","evidence":["..."]}
```

`RECOVERY_ROLE` is a durable classification decision, not a measurement or a
recovery waiver. The initial accepted role is `SCAFFOLD`; its nonblank reason
must be one real text line, with no control/line-separator characters,
embedded `ORIGINAL:` / `RECOVERY_ROLE:` tokens, or C block-comment delimiters.
That restriction prevents the rationale from manufacturing or terminating
neighboring annotation syntax. The optional binding rationale remains attached
immediately after `ORIGINAL`, so both annotations retain independent,
unambiguous attachment rules.

No role annotation means `unclassified`, not `application implementation`.
Role does not replace original identity, mode/state, claims, spans, source body
region, or historical obligations. Inventory may report whether a source body
region was extracted and its existing derived state by role, but that is not a
recovered/implemented count: region text can include sentinels or comments, and
source state is not a behavioral proof. Role does not remove a mapping from
identity checks, measurements, or preservation.

The source reader ignores annotation-looking lines inside multiline C++ raw
string literals. Ordinary quoted strings and prose remain non-directives under
the existing source grammar. This section adds no CLI or project-specific
filename rules.

## Unbound original identities

`UNBOUND` preserves an original entry and its complete declared spans without
pretending that an artificial adapter is a source implementation:

```cpp
// ORIGINAL: 0x00401234 sub_401234 0x00401234-0x0040123C UNBOUND
```

The derived mode, state and recipe are `unbound`; there is no definition region,
emitted-symbol hint or compiler recipe. A pending mapping may live in an
ordinary configured, non-built interface file or alongside recovered records
in a configured, built product translation unit. In either case it remains
annotation-only: it adds no body, binding, or implementation. Never place it in
a legacy seed root or in an interface file that is also a build input.
The `.recovery.h` suffix remains reserved for dependency-component manifests;
it is not a generic annotation-file suffix. No project-specific filename is
required by the package.

Existing historical byte/shape tokens and useful lessons survive a migration
through the native writer. They remain restoration obligations, not evidence of
a currently matching implementation. Do not add a claim by writing a new token.
Identity checks still detect lost historical claims; they do not authenticate
span changes or prove a C++ body. Empty/invalid spans, emission/body/context
facts, source roles and fragment relations cannot be attached to UNBOUND.

Inventory, ownership context and quality reports expose these records as pending,
without assigning a source TU or class from their storage path. Their annotation
hosts remain editable evidence locations. Measurement/matching returns unknown
without compiling a substitute; recording refuses. An unclaimed UNBOUND identity
also remains unknown in whole-source matching. Strict task checks cannot satisfy
it with an incidental same-named function, dependency alias, shared-body alias or
another competing product candidate.

Retirement and return to a real body are explicit coordinator-reviewed source
migrations using the native reader/writer/remover and guarded publisher. Transfer
the same identity, spans, historical claims and useful findings into its genuine
owner before removing the pending mapping, then run fresh compilation/matching
and the required continuity/reference checks. Worker mode-change protection is
unchanged: this format does not authorize an autonomous worker to rewrite a
binding, expand scope or accept a regression. It grants no coverage, exclusion,
matching, structural, linked-selection or runtime waiver.

## Original-function binding rationale

The native `recover bind` command adds a new, unverified function identity to an
existing source TU using explicit original spans, source freshness and evidence.
It uses the package marker writer; it does not stamp matching, infer boundaries,
write a body, rehome existing product bindings or authorize recovery scope.
See the package README for its arguments and publication limits.

An immediately adjacent `// RECOVERY_BINDING: v1 {"reason":"...","evidence":["..."]}`
comment records the non-derivable basis for that mapping. The adjoining `ORIGINAL`
marker supplies its identity and spans, so those are not copied into the rationale.
Both fields are required, with nonempty single-line text and evidence references.
Malformed/orphaned records fail source integrity. Native inventory and task context
carry this rationale to agents. Run results, timings, spelling-search attempts and
current match status do not belong here. Existing historical LEVER/TRIED comments
remain legacy seed evidence, not the destination for new run logs.

Delegated seed binding separates these inputs explicitly: `binding.reason` and
`binding.evidence` supply the source rationale, while top-level `evidence`
explains the coordinator decision. Request hashes, impact counts, permission
checks and compiler-run diagnostics belong to the latter, not the source comment.
Neither evidence channel substitutes for the other.

## Emitting translation-unit context

A mapping whose original marker stays in one canonical source file but whose
body is not emitted by the marker host's configured measurement recipe may
carry an adjacent `// compile_context <project-relative-tu>` fact. This names the
current measurement compilation witness, not original-TU ownership or an
assertion that no other recipe can emit the body. `body` continues to name the
definition source; `context` names the compilation unit used for current
measurement and matching. The marker host remains the selection key for
`--in`, address and symbol lookup. Context must be a canonical, existing,
non-seed product translation unit with a configured source extension and
compilation-database recipe. The reader checks only path syntax; project-aware
checks establish that configuration.

Context records no match claim and grants no linker selection or acceptance
evidence. Historical measure/record/check-matches route through it; strict
task/restoration application verification refuses context mappings rather
than score the marker host. Native preservation refuses a context mapping in
any selected marker host, including fragment closure; unchanged context facts
in unrelated hosts remain outside-protected and edits to them fail the outside
binding check. Selected-host support needs dedicated current per-version and
per-flag body damage witnesses. The guarded writer is
`match_recovery.source.write_context`; it preserves original identities,
claims and lessons. Both ends of a
`RECOVERY_FRAGMENT` relation must declare the same `compile_context` metadata;
the resolver does not infer equivalence from an implicit host or path suffix.

## Non-callable function fragments

A function's existing `ORIGINAL` marker may list disjoint image spans separated
by semicolons. They remain one function identity, not independent source bodies.
The masked measurement path currently supports a narrowly proven i386 EH
primary/cold pair: explicit registration and exception-metadata references must
join both original spans to an independent emitted function and its sole
associated code child. It compares all declared bytes, not the enclosing address
envelope. Other multi-span shapes remain refused. This is distinct from the
terminal fragment relation below and does not prove strict reference targets,
class ownership, runtime behavior or complete executable acceptance.

A separately catalogued terminal span can belong to an existing source method
instead of an independent function. Preserve both original identities, spans and
historical claims; immediately after the child's `FILE` marker, record:

```cpp
// RECOVERY_FRAGMENT: v1 {"parent_address":"0x00401200","parent_symbol":"_parent","reason":"verified fallthrough into the parent epilogue","evidence":["pinned:epilogue-reference"]}
```

The parent must be one earlier, non-fragment `FILE` mapping in the same TU,
with the explicit emitted symbol and an adjacent span. Version 1 supports one
terminal child and one contiguous parent entry span. Ambiguous, seed-only,
component-owned, nested or unsupported relations refuse. Evidence must establish
the relationship; adjacency alone does not. The child is not a callable symbol
or relocation target, and must not be counted as another recovered function.

Native measurement resolves support from the captured source inventory and
compiles the real parent. Selecting the parent compares the combined extent;
selecting the child reports its complete slice with a separate parent result.
No guessed instruction search or offset is used. Child success requires the
whole parent to match. Missing physical ownership, changed layout or unsupported
relocations stay unknown. Legacy masked-byte matching remains distinct from
strict reference-aware verification. Every declared byte, including terminal
NOP/INT3 bytes, participates; only independently bounded COFF alignment padding
outside the mapped span can be omitted.

The reader/writer, inventory, task context and restoration preserve this relation.
Removing a parent while retaining its fragment refuses. Recording a child or its
parent currently refuses before measurement/publication: combined-extent claim
publication is not implemented. Read-only measurement does not grant claims or
prove original class layout, lifetime, linked selection or executable acceptance.

### EH cleanup fragments (v2)

A catalogue may map each generated C++ EH unwind action of a function as its own
`FILE` identity, leaving the parent's cold span as only the 10-byte handler stub.
Keep those identities and their `RECOVERY_BINDING` rationale; after the child's
marker (or after its binding line, which must still follow the marker), record:

```cpp
// RECOVERY_FRAGMENT: v2 {"evidence":["pinned:FuncInfo unwind row"],"kind":"eh_cleanup","parent_address":"0x004DFAD0","parent_symbol":"?editor_tech@Console@@QAEXXZ","reason":"generated EH unwind action"}
```

The parent is the one non-fragment mapping in the same file at that address
whose emitted symbol (`symbol` fact, else name) is `parent_symbol`, with an
emitted body (any mode but `UNBOUND`/`EXCLUDED`), the same `compile_context`
and exactly two spans: a primary at its address and a later cold span. It may
follow its children in the file. The children, ordered by address, must tile
contiguously from the first action to the cold span's start. Anything else
refuses the whole file. Seed, component, duplicate or mixed v1/v2 support
refuses measurement of every selected member.

`measure`, `check-matches`, `diff` and `permute` measure the parent once over
its primary span and the combined cold extent (first child to the stub's end)
through the complete EH-region comparison; the source span is not rewritten.
Selecting only a child compiles the parent as support. A child is BYTE_EXACT
only when that whole parent comparison is; a measured difference is MISMATCH
and an unknown parent stays unknown. Strict application/task verification
refuses v2 relations, and `record` refuses children and their parent as for v1.

## Compact object bindings

`RECOVERY_OBJECT: v1 <start> <emitted-symbol>` binds an original object start
beside the owning source definition. `RECOVERY_OBJECT: v2 <start> <end>
<emitted-symbol> <evidence-address>` additionally requires the independently
bounded initial storage; end is exclusive. All addresses use `0x` notation.
The configured image pin/address space supplies the remaining original identity.
Source bounds and the evidence anchor are load-bearing inputs, not a current
measurement. The installed `recover check-data` computes compiler extents, initial
bytes and relocation-target agreement; missing bounds stay unknown. The active
workflow explains history/review preservation and lifetime limitations.

An unbounded direct v1/v4 object binding can also witness a file-local ordinary
data definition. Strict function-reference verification requires one fresh,
unique COFF static data symbol in a non-COMDAT, non-associative ordinary data
section in that annotation's owning translation unit.
Its start is resolved only for references to that exact local definition, never
exported as a global target or used to place the surrounding data section.
For the existing v1/v4 fallback, the same spelling in another unit,
undefined/common/weak or section symbols, code and duplicate definitions remain
unresolved. Bounded/member-backed local objects retain their separate
unsupported proof obligations; a local start does not establish initializer
bytes, allocation bounds, lifetime or linked selection.

Version 6 explicitly scopes a direct unbounded alias to its owning translation
unit:

```cpp
// RECOVERY_OBJECT: v6 <start> <old-symbol> target local <current-symbol>
```

The historical ID remains globally unique. The current spelling is resolved
only as `(source unit, current symbol)` and must name one ordinary static,
non-code definition in that exact COFF object. Identical v6 target spellings
in different TUs are independent; a same-TU collision remains unresolved.
Version 6 does not add an object extent, initializer claim, global target, or
lifetime proof. Versions 1 through 5 retain their existing resolution behavior.

Version 3 binds an old object identity to a named embedded member of a current
parent object. The unbounded and bounded forms are:

```cpp
// RECOVERY_OBJECT: v3 <start> <old-emitted-symbol> member <parent-symbol> <member.path>
// RECOVERY_OBJECT: v3 <start> <end> <old-emitted-symbol> <evidence-address> member <parent-symbol> <member.path>
```

The old symbol, original start, optional exclusive end and evidence anchor retain
their historical identity and obligations. `parent-symbol` names the current
compiled COFF data definition; the path names direct embedded CodeView
members. A path may begin with one root-array index, or a named member segment
may select a fixed array element with canonical decimal
`[index]` syntax, for example `entries[0].words[7]`; the index is checked against
the fresh `LF_ARRAY_ST` byte extent, element type and supported integral/enum
subscript type in that owner object. Leading zeroes (except `[0]`), signs and
whitespace are not accepted. It does not follow pointers. A named member may be
inherited through complete, nonvirtual CodeView bases when their recorded offsets
and extents fit each containing UDT and exactly one base path declares that name.
A direct declaration hides same-named base declarations. Ambiguous/repeated
base paths, incomplete or malformed base records, and virtual-base searches stay
unknown; no vbtable or guessed adjustment is used. Each fresh owner object must
provide one unambiguous standalone CodeView definition and every selected member
or array-element extent must fit its containing UDT. Several old members may share one parent only
in the same source unit and only when fresh layout plus original addresses imply
one consistent parent base. A historical object symbol cannot also name a current
member owner; that collision would redirect old relocations. Unsupported, missing
or ambiguous layout remains unknown.

A bounded direct v2 parent may share its original start with exactly one unbounded
v3 member only when fresh CodeView proves that member begins at offset zero. The
parent and child must be in the same source unit and original image/address domain;
the child must name the direct parent's emitted symbol, with no target alias. This
narrow case does not relax bounded-span overlap checks or permit a second same-start
identity. The ordinary member-layout and parent-base checks still apply.

A bounded v3/v5 member that starts after its bounded direct parent's start may
also lie entirely inside that parent's extent (same unit and original, no target
alias). Such nested members must not overlap each other. An offset-zero member
keeps the unbounded same-start rule above. Any other overlap still refuses.

For a bounded v3 record, initial bytes are compared with exactly the resolved
member slice. A root-array index selects pointer storage only; it never follows
or dereferences that pointer. A relocation wholly inside that slice is rebased against the parent
base and keeps its COFF addend; a relocation crossing the slice boundary or using
an unsupported form does not borrow adjacent-member bytes and remains unknown.
Object-reference scheduling recognizes both historical child IDs and current
parent symbols, but compilation remains read-only and does not expand edit scope.
The member path is structural source evidence, not a byte claim, lifetime proof,
final-link selection proof or game acceptance.

Version 4 retains a direct object's historical symbol while naming its current
COFF definition. Both bounded and unbounded forms are supported:

```cpp
// RECOVERY_OBJECT: v4 <start> <old-symbol> target <current-symbol>
// RECOVERY_OBJECT: v4 <start> <end> <old-symbol> <evidence-address> target <current-symbol>
```

The old symbol, start, optional extent and evidence remain the recovery identity
and initializer obligation; `target` names the source definition that must be
present in the current owner object. Relocations resolve only through that
current name, not through the old spelling. The target must be unique in one
source owner and cannot collide with another historical object identity or
member owner. Direct target aliases and member paths are mutually exclusive.
Bounded records still require fresh ordinary COFF definition and exact CodeView
extent, initializer and reference evidence. A bounded target may be a file
static of the owning unit (COFF storage class 3): it is then validated through
the same-owner local route (unique ordinary definition, CodeView extent equal
to the declared span), never as a global target. Rebinding does not prove allocation,
lifetime, final-link selection or runtime ownership.

Version 5 retains a bounded old object identity as a half-open slice of a
current root-array definition:

```cpp
// RECOVERY_OBJECT: v5 <start> <end> <old-symbol> <evidence-address> member <parent-symbol> [begin:end]
```

The slice must be the entire path: no preceding/following members, indices or
pointer traversal. Both indices use canonical unsigned decimal spelling; require
`0 <= begin < end <= element_count`. There is no unbounded v5 form. Version 3
continues to reject slice syntax. Fresh standalone CodeView `LF_ARRAY_ST`
metadata supplies the element size and count, with the same integral-subscript,
complete-element and byte-extent checks as fixed-index paths. The selected offset
is `begin * element_size`, and its extent is `(end - begin) * element_size`;
it must fit the parent and equal the retained original bound for initial-data
acceptance. A root pointer is not an array; an array of pointers selects only
their storage and never follows them. Reports identify the array type, element
type and range explicitly; they do not invent a scalar or array type for the
slice (`type_index` is null). Existing parent-base consistency, exact initializer,
contained-relocation, namespace and ownership checks remain required. This view
does not establish original allocation bounds, lifetime or final-link acceptance.

Version 6 opts a direct unbounded alias into explicit TU-local name scoping:

```cpp
// RECOVERY_OBJECT: v6 <start> <old-symbol> target local <current-symbol>
```

The old identity remains globally unique. The current name is qualified by the
annotated source unit and must resolve to one ordinary storage-class-3,
non-code data definition in that unit's COFF object. Identical v6 target names
in different TUs are independent, and a v6 target is never exported as a
global or external relocation target. Same-unit collisions and conflicts with
another current source namespace remain refused while those namespaces lack
TU-qualified bindings. Version 6 is unbounded only: it proves no initializer
extent/content, lifetime, placement or linked selection. Versions 1 through 5
retain their prior resolution behavior.

`match_recovery.object_writer.write_object_bytes` is the pure, add-only writer
for these object bindings. Supply the complete current `parse_objects` snapshot
and reviewed `ObjectBinding` additions; their one-based lines anchor insertion
before current source lines (or one past the last line). It preserves original
source bytes, checks owner/image identity and conflicts, and reparses the result.
It refuses unsupported lexical forms and insertion inside block comments.
It performs no file IO or publication and does not infer symbols, allocation
bounds, initializers, acceptance or recovery permission. Compiler evidence and
coordinator-authorized publication remain separate requirements.

`match_recovery.object_writer.replace_object_records` is the pure rehome
transformation for a reviewed v3 member/v5 slice migration, v4 direct-target
change, or explicitly authorized v4-to-v6 local-target promotion. Supply the complete object-annotation
snapshot and bytes for every affected source unit; one-for-one replacements retain
old symbols, original addresses, spans and evidence anchors while changing only
the parent/path and insertion unit/line. It reparses the result and refuses
stale/incomplete snapshots, duplicate identities, parent/target-owner aliases and
insertion inside a block comment. The caller still owns fresh on-disk validation,
review and guarded publication; the transformation itself writes no files.
Selected records and destination anchors must precede the first line splice;
unrelated records in an untouched spliced suffix remain byte-for-byte intact.
Promoting a former member-backed identity to a direct v4 target additionally
requires its exact origin entity ID in `direct_owner_promotions`. Promoting an
unbounded v4 direct alias to v6 `target local` requires the exact entity ID in
`local_target_promotions` and preserves its target spelling. Every grant must
be consumed by one such replacement; default owner-loss refusal remains.
Promoting an existing unbounded v4 direct alias to the explicitly scoped v6
form requires its entity ID in `local_target_promotions`; the promotion must
retain the same target spelling and cannot change its identity or extent.
This transports an interpretation and never proves the new compiled layout.

## Source-owned associated compiler data

`// RECOVERY_ASSOCIATED: v1 <kind> <owner-entry> <data-start> <exclusive-end> <referencing-instruction>`

The supported kinds are `switch_targets` and `switch_selector`. These are
interpretations of compiler-emitted storage, not C++ arrays to manufacture and
not new function identities. The owner is an existing, uniquely mapped function
in the same source unit. Its original code spans and historical claims remain
unchanged. The evidence address identifies the original instruction that indexes
the declared data, not a guessed compiler label or a nearby return instruction.

Source interpretation requires the owner mapping's first span to be an
independent primary span beginning at the mapped entry. Detached secondary spans
may remain attached to that mapping, but associated data and its evidence must
stay outside those spans and inside the primary respectively; fragments remain
ineligible. Collision checks cover every mapped code span in the source tree.
This source-level allowance preserves the full mapping without qualifying a
compound layout: native associated-binary and bound-object checks retain their
existing refusal for EH/multi-span owners, so such evidence remains `UNKNOWN`
until binary support is established separately.

The bounded strict checker supports one independent i386 root COMDAT with
same-layout code and trailing data. It checks the original instruction and PE
relocation, the corresponding candidate operand and local COFF relocation, every
jump-table target or selector byte, and the complete comparison envelope including
alignment gaps. A recognized unsigned guarded-dispatch path must establish the
complete table domain; a single operand reference is insufficient extent evidence.
Multiple direct-index target tables are supported without selectors when each
original dispatch independently proves its complete guarded index domain.
Multiple target/selector pairs are supported when every selector uniquely follows
its target table and each original dispatch independently proves its complete
domain. Mixed or partially paired multi-table populations remain unsupported.
Every indirect jump must belong to a declared table, and all original
table destinations and direct CALL/branch/LOOP-family destinations participate in every
guard's incoming-edge checks. Calls entering the range check or ordinary code
remain supported; incoming transfers after the compare or guard refuse.
LOOP-family transfers also refuse within the protected straight-line corridors.
Direct control targets inside the parent body must be decoded instruction
boundaries; overlapping streams remain unsupported. External callees remain
outside that parent-body boundary check. Immediate far CALLs require unsupported
segment-context proof; ordinary indirect callbacks outside guard corridors retain
the existing contract. Adjacency
alone does not prove a pair. Missing groups, cross-group guard bypasses and
unmodeled indirect jumps refuse verification. A physically complete multi-direct
candidate with a proved whole-envelope boundary mismatch reports FAIL before
qualifying cells at original offsets; its candidate-cell layout remains unproved.
This failure-only path never admits shifted tables or bypasses cell proof for PASS.
Short candidates and existing singleton/selector refusal paths are unchanged.
Candidate anchor errors are retained: an
otherwise exact byte/reference result refuses if physical local-anchor evidence
is unsupported. Known mismatches retain FAIL and expose unsupported anchors as
UNKNOWN. This closes an earlier unsafe acceptance of equal-address nonlocal
anchors; legitimate same-section local labels and addends remain supported.
Intergroup padding is restricted
to one to three NOP/INT3 bytes before a DWORD-aligned target table, or exactly
the original/candidate-identical two-byte `MOV EDI,EDI` between a declared
selector's end and the next aligned target table. Relocations in gaps refuse.
One exact `.debug$F` FPO child is supported only after native section, symbol,
association, relocation, alias and incoming-reference validation. Its full
metadata witness is retained, and its extent must equal the declared code/data
envelope. This does not prove original FPO correspondence or linker removal;
other metadata, EH, data and executable children remain unsupported.
The narrow i386 alignment domain admits NOP/INT3 fill and exactly an identical
two-byte `MOV EDI,EDI` or the unprefixed three-byte default-width
`LEA r32,[same_r32+disp8(0)]` (no index, segment override or REX prefix) between
an independently terminated body and its immediately following DWORD-aligned
target table. The LEA form is admitted only when the original and candidate gap
bytes are identical. It does not trim at a return, mask table cells, infer bounds from
the candidate's length, or replace an unresolved relocation with a passing mask.
Unclaimed bytes, overlaps, extra entries, wrong targets/maps, absent evidence and
unsupported EH/multi-entry layouts cannot pass. Ordinary checks without these
explicit bindings retain their existing boundary rules.

Use the package's guarded pure `associated_writer.write_associated_bytes` for
additions against a complete parsed source snapshot; the coordinator owns
on-disk freshness and publication. Source trials use frozen interpretations and
refuse attempts to replace them inside a body experiment. Syntax checking alone
does not prove physical emission, ownership, linked retention or runtime behavior.
This proof does not weaken any full-project or automatic acceptance prerequisite.

The associated-data reader and writer admit only the lexically understood
prefix strictly before the first physical backslash/trigraph line splice.
Later splicing cannot affect that earlier prefix. At or after the first splice,
apparent association records refuse even if the partial lexical walker would
consider them block-comment or raw-string text; it does not guess the remaining
translation-phase context. Other guarded source writers retain their own rules.

## TU-private literal bindings

`// RECOVERY_LITERAL: v1 <start> <exclusive-end> <emitted-symbol> <evidence-address>`
beside a literal use declares its original bounded storage. The owning translation
unit is the source file containing the annotation; identical compiler symbols in
other TUs do not share that identity. Explain the independent correspondence in
adjacent source prose. The evidence address anchors review/restoration obligations
to an original function; it is not a current measurement or the address of a pointer
variable. Keep ordinary inline C++ literals, not measurement-only global variables.

Native verification compares fresh, separately bounded emitted storage and then
uses the address only for references in its owning TU. Current i386 support requires
an independent literal COMDAT with its own complete extent, or an unpooled VC6
`$SGn` string label in ordinary non-COMDAT `.data`/`.bss`. A `$SG` label's extent
runs to the next label (or the section end); it must hold no relocation or alias,
the declared span must end at the terminator, and only zero alignment padding may
follow it. `$SG` numbers are positional within the TU: adding or removing an earlier
literal renumbers them, and a stale binding then names a missing or different label
and refuses or fails rather than passing. `uv run recover rebind-literals --image
<image> [--unit <tu> ...] [--since <rev>] [--write]` re-identifies such stale symbols:
it compiles each selected TU through the configured compiler, finds the `$SG` labels
whose storage (by the rule above) holds exactly the original `[start, end)` bytes,
and resolves identical unpooled duplicates only by a label shift every proven
binding in the TU admits, else by a unique assignment that keeps the bindings'
existing label order. It reports `previous -> symbol` per line and is a dry run
(exit 1 when rebinds are pending) unless `--write`, which rewrites only the symbol
token through the guarded publisher. Valid bindings stay untouched; ambiguous,
missing or trial-disagreeing ones are reported unproven (exit 3), never guessed.
Extents, evidence addresses and claims never change, so this is not the content
search forbidden below. Other ordinary/static or ambiguous
storage remains unknown. Embedded-NUL and wide data use the full section,
not a first-terminator guess. Bindings do not prove linker selection or lifetime.
Use the pure `literal_writer.write_literal_bytes` for reviewed additions against
the complete parsed source snapshot (`rewrite_literal_symbols` is its
symbol-token-only counterpart, used by `rebind-literals`). It preserves existing source bytes and
bindings and refuses unsafe insertion anchors; the coordinator still owns
freshness, independent correspondence review and guarded on-disk publication.
Removing, moving or rebinding a declaration retains its historical obligations;
variant decks cannot change it. No instruction operand under test or repeated-content
search may establish this source correspondence.

`// RECOVERY_LITERAL: v2 merged <start> <exclusive-end> <emitted-symbol> <evidence-address>`
declares the same TU-private reference to a constant the linker folded with
other units' copies (for example a VC6 `__real@8@...` double). Several merged
literals, each in its own unit, may name one exact extent, and one may share it
with another unit's object binding that starts there (bounded objects must have
the same extent); that object's emitted name may equal the literal's. A v1
literal stays exclusive, and partial overlaps, generated tables, same-unit
objects and differing extents still refuse. The literal resolves first in its
own unit; it never borrows the object's target.

## Declared post-link image patches

`// RECOVERY_IMAGE_PATCH: v1 <start> <exclusive-end> nop`
`// RECOVERY_IMAGE_PATCH: v1 <start> <exclusive-end> nop-jmp <jmp-address> <jmp-target>`

declares that the pinned image's bytes in `[start, end)` were overwritten in the
linked file after the build, so no source spelling can produce them. The source
keeps the code as it was compiled; the patch is a property of the shipped image.
Addresses are eight-digit `0x` image addresses. `nop` states that every byte of
the span is `0x90`. `nop-jmp` states `0x90` bytes around one five-byte `E9 rel32`
at `jmp-address` whose destination is `jmp-target`. Put the line in the marker
host of the function whose mapped span contains it, beside its `ORIGINAL` line,
and explain in adjacent prose why the span is a patch and what the replaced
statement was (a nop run is not VC6 output; its length; what the surrounding code
still reads or tests; stale relocation entries; the same patch in a sibling build).

The declaration belongs to the one function whose `ORIGINAL` span contains it;
it is read from the marker host, so a candidate source or variant deck cannot
add, move or remove it. A malformed line, overlapping declarations, or a span
that crosses a mapped span's boundary refuse every measurement of that record.

The masked comparer (`recover measure`, `check-matches`, `record`) then checks:

- the image holds exactly the declared bytes over the span (for `nop-jmp` this
  verifies the jump's place and destination); anything else is `REFUSED`;
- the compiled body decodes to complete instructions that start at the span's
  first byte and end at its last, with no instruction or relocation field
  crossing either edge;
- the compiled span has an absolute (`DIR32`) field exactly where the image's
  base-relocation table still has an entry inside the span, and nowhere else.
  Patching a linked file leaves that table alone, so stale entries are the one
  record the image keeps of the replaced code;
- every byte outside the span, and every bound reference outside it, as usual.

When the compiled side fails its conditions the patch is not applied and the
comparison runs on the unmodified bytes, which cannot be exact. When they hold,
the declared bytes replace the compiled span (with its relocations) and the
ordinary comparison decides. The result is never a plain pass: the comparison
carries `image_patches` (one entry per applied span, listing the compiled bytes,
instructions and relocation targets that were NOT compared with the image, and
the stale relocation bytes), its diagnostic says "exact outside declared
post-link image patch span(s)", and `check-matches` and `record` list such
addresses under `image_patched`. No new claim token exists: `record` writes the
ordinary `BYTE_EXACT` token, and the claim is qualified by the declaration that
must stay beside it. Removing the declaration makes the claim fail like any
other regression.

Limits. The instructions inside the span are not compared with anything except
through their length, their edges and their absolute-field positions, so the
replaced statement rests on the source evidence, not on the verdict. Only the
masked comparer applies declarations: the strict associated-data route
(`RECOVERY_ASSOCIATED` owners), linked-image comparison, `recover permute` and
the fast screens in `recovery/tools/` do not, and report such a function as not
exact. Function fragments are not supported.

The build applies the same declarations after linking (`recover
apply-image-patches --exe <linked> --map <its MAP> --out <patched>`, a CMake
post-link step): `build/OpenSMACX.patched.exe` is `build/OpenSMACX.exe` with
each declared form written at the function's built address (its emitted symbol
in the link's own MAP) plus the span's offset. The linked executable is never
modified: the MAP, the debugger sidecar, the link observation and every linked
recovery check describe the linker's output, and the patcher must find the
compiled instructions there. A patch is written only when the built bytes decode
to complete instructions covering the span exactly (the comparer's rule), no
base relocation field crosses a span edge, the bytes are not already the patch,
and a `nop-jmp` destination is an instruction start inside the same function
(the jump is relative, so it moves with the function). Relocation entries are
left as they are, as the original patcher left them. Patches are independent:
each is verified and written on its own. The report's `result` is `pass` (every
declared patch written, exit 0), `partial` (the output holds the patches under
`patches` and lacks those under `refused`, each listed with its reason; exit 2)
or `fail` (nothing could be written, the output is removed; exit 1). A
`partial` output is not the reproduced image. `--warn-only`, the CMake default,
prints the refused list and exits 0; any refusal fails the build only with
`-DOPENSMACX_REQUIRE_IMAGE_PATCHES=ON`. The output is renamed into place from a
temporary file, so an IO error never leaves a half-written one.
The source declarations are the only list of patches.

## Shared original function bodies

`// RECOVERY_SHARED: v1 <start> <end> <emitted-symbol> <evidence-address>`
beside an additional method definition states that it shares an already mapped
original function's complete contiguous span. End is exclusive; addresses use
`0x` notation. Keep the canonical `ORIGINAL` identity and its historical claims.
Do not duplicate that marker for each method or infer a binding from equal bytes
alone. Explain the original call/table evidence in adjacent ordinary comments;
the evidence address anchors the interpretation to its recovery ownership task.
An old catalogue class name does not establish the shared code's class owner.

Native task checks and variant decks compile declared shared owners when referenced
or required by a scoped evidence anchor. Each emitted method gets an independent
strict extent/bytes/reference result, in every configured trial. Only freshly
passing methods supply reference targets to callers, tables and bounded data.
Unfinished placeholders, missing definitions and unproved reference cycles stay
unknown. Shared bodies do not increment the canonical claim population, and
passing bytes do not establish semantic names, prototypes or complete hierarchy.
Removal, rehoming or reinterpretation retains task-history review requirements.
Variant decks may change bodies but cannot change these binding decisions.

## Compiler-generated implicit destructor members

`// RECOVERY_GENERATED_MEMBER: v1 <complete_destructor|deleting_destructor>
<start> <end> <emitted-symbol> <constructor-evidence-address>` binds an
implicit compiler-generated destructor entry to one actual class declaration.
Place one or more markers immediately before that declaration. End is
exclusive; addresses use `0x` notation. This is a source-owned interpretation,
not another `ORIGINAL` identity, claim, C++ body, thunk, or linker alias.

The emitted symbol must be a supported MSVC complete destructor (`??1`) or
scalar deleting destructor (`??_G`) whose decoded class owner matches the
anchored global class. The evidence address must name one mapped, implemented
constructor of that same class. A `complete_destructor` interpretation is
valid only when the class does not declare a destructor; a `deleting_destructor`
may exist with an explicit destructor. Unsupported ABI names, missing or
ambiguous classes/constructors, macro-generated members, conditional class
definitions, and unsupported lexical contexts refuse instead of guessing.
Conventional `#pragma once` and file-wide `#ifndef` include guards are
understood. Current support is limited to unqualified global class declarations.

The source path, class owner, kind, original span, emitted symbol, and
constructor evidence define the stable interpretation. The annotation line is
diagnostic only. For header declarations, the compiler context is derived from
the mapped constructor's configured recipe; an absent or ambiguous carrier
remains unknown. The native shared-function checker proves every observed
external definition and requires that derived carrier. A missing definition or
one bad duplicate cannot borrow a passing copy. These checks establish a
bounded emitted-code correspondence, not complete class layout, lifetime,
linker selection, runtime behavior, or project acceptance.

This is separate from `RECOVERY_GENERATED`, which remains limited to vtables
and vbtables, and from `RECOVERY_SHARED`, which requires an authored method
definition. A class declaration's braces cannot serve as a shared method body.

## The grammar

One marker, valid in any comment form (`//` or inside `/* */`); the whole
map is `grep -rn "ORIGINAL: 0x" game/ libs/`. The marker NAMES the piece before
saying how to read it: the mangled name and the image spans ride the
marker line, ahead of the keywords — an annotation that cannot say what it
names and where the piece ends in the image cannot be added. (Moved to
this spelling 2026-08-18; the `// name` and `// spans` fact lines came
out of the tree with it.)

**`name` is what the IMAGE calls the piece, and it is not always what this
tree emits for it.** A body that re-expresses a compiler-generated construct
— an adjustor thunk, an atexit destructor, a scalar deleting destructor —
carries a symbol of its own by design, and a catalogued name can simply be
wrong about a return type (`?map_init@@YAXXZ` says void over a body
`game/map.cpp` defines as `BOOL __cdecl map_init()`). Both are recorded, as
two facts rather than one corrected into the other:

```
// ORIGINAL: 0x0041B4C0 ?on_scrolling@BaseWin@@QAEXHH@Z 0x0041B4C0-0x0041B4D7
// symbol    @base_win_on_scrolling_redirect@16
```

A `// symbol` line names the symbol THIS TREE'S compiler emits, measured
from the object rather than guessed, and its value is a single token — the
key alone cannot be trusted, because the source carries 2,037 prose lines that
begin `// symbol ` and every one of them is a sentence. 1,543 were written
on 2026-08-19 for the records the build compiles. Every reader goes through
`match_recovery.source`, which reads this fact, and an annotation without one is simply a
piece whose emitted name is its `name`.

For a signature correction of one mapping (return type, calling convention or
static storage), use `recover correct-symbol <address> --in <file> --to
<decorated> --source-sha256 <digest> --reason <text>`. It requires fresh
compiler emission of the new symbol without the old one and writes only this
fact, leaving the `ORIGINAL` marker and its claims intact. See the package
README.

To correct a mapping's span list (a seed chunk shared by several entries, or a
routine that needs its own mapping), use `recover correct-spans --in <file>
--set <address>=<spans> ...`. It rewrites only the span field of the selected
markers, keeps address, name and claims, and requires every removed byte to
stay owned by another mapping, optionally one bound in the same operation with
`--assign-*`. See the package README.

For a compiler-observed symbol change, `match_recovery.source.write_symbol`
prepares an explicit fact update from original bytes and a fresh reader record.
`write_symbols(raw, updates)` applies a one-file batch of `(record, symbol)`
pairs against one complete input snapshot, validating the combined result once.
Duplicate updates and stale records refuse the entire batch. This is useful
when a header change renumbers compiler-local helpers across an ownership group.
It preserves the historical marker, claims, lessons and unrelated bytes; ordinary
`write`/`write_file` still deliberately leave fact blocks untouched. Publish the
result through `source.publication.publish` with current-input validation and
task authorization. This operation neither measures nor grants a claim. Duplicate
or shadowed facts and stale snapshots refuse; facts never belong to a neighboring
`ORIGINAL` marker. The bounded writer also refuses raw-string or line-spliced
source rather than guessing its lexical context. Recompile after publication:
adding a physical annotation line can affect uses of `__LINE__`.

`match_recovery.source.write_kind` provides the corresponding guarded update
for an existing catalogue `// kind` fact. It takes original bytes, a current
reader record and one annotation-safe token; it preserves identity, spans,
claims, lessons, bindings and neighboring facts. Duplicate or malformed facts
and stale snapshots refuse. This preserves historical application/dependency
classification during migration; it does not infer ownership, verify behavior,
authorize a migration or grant matching. Ordinary `write` still leaves existing
fact blocks untouched.

An adjacent `// body` fact names the source file containing a definition hosted
elsewhere, for example `// body libs/jackal/stringstruct.h` for a header-defined method.
The guarded pure `source.write_body` updates an existing fact; explicit
`insert=True` also permits a missing fact after the marker and any adjacent
binding rationale. `source.remove_body` removes exactly one existing body
location. All three operations preserve other identities, claims, lessons and
facts and require a fresh complete reader snapshot; malformed, duplicate,
stale, macro-contained, spliced or raw-string contexts refuse. They do not infer
definition presence, compiler emission or recovery acceptance. Removing a
location fact is appropriate only after a coordinator has verified the body's
new canonical source owner; the writer itself makes no such determination.
Keep the canonical original marker in its owning TU, not a duplicate per emitted
copy. The fact is a load-bearing location/ownership interpretation, not a claim
that the body compiles or matches. Native preservation additionally requires
compiler-observed body-damage witnesses before attributing copies in other TUs;
matching symbols alone are insufficient. Export and other independent metadata
remain separate verification requirements.

An explicit body fact does not authorize extracting a later caller or unrelated
definition from the marker file. The single-file reader leaves external body
text pending (including explicitly named same-file definitions); snapshot-backed
discovery finds only a lexical candidate. Comments,
declarations, ambiguous overloads and unsupported source forms are not definition
evidence. Advisory quality scans use captured text and make no compiler identity
claim. Native verification and recording additionally qualify
supported ordinary free functions with fresh compiler overlays: an unchanged
overlay must reproduce the ordinary object, then renaming the declared definition
must remove the exact original emitted symbol and produce its renamed counterpart
with the same ABI decoration. Controls are batched per TU and compiler trial and
never supply matching bytes or alter tracked source. Members cannot be renamed,
so three member forms instead get a per-member removal control (the unchanged
overlay must still reproduce the ordinary object, and the edit must remove the
emitted definition): a member defined inside its unique global class body, whose
name occurs once at member level (`~Gamma() { close(); }` becomes `~Gamma();`);
an out-of-class destructor definition, which is deleted; and an implicit
destructor of a unique global class that declares none and has no
preprocessor-controlled or macro-like members, which gains a `~Owner();`
declaration. A declared-only member, a typo'd owner or member, an ambiguous
class and other out-of-class members remain unresolved. Unsupported member/declarator
forms or compiler clients remain unknown. This establishes current compilation
attribution, not historical TU boundaries, linked selection or runtime acceptance.
Diagnostic measurement and assembly diffs retain their ordinary compiler trials:
they show compiled-byte observations and captured source-line candidates, with
body attribution explicitly unchecked. They do not bank claims or waive admission.

```
ORIGINAL: 0x00401640 ?init@Game@@QAEHH@Z 0x00401640-0x00401B00
                                  the function definition that follows is
                                  the decompiled body; it is extracted and
                                  measured in generated VC6 scaffolding
ORIGINAL: 0x00403B70 ?f@Win@@QAEXXZ 0x00403B70-0x00403F00 FILE
                                  the WHOLE file is the translation unit
                                  for this address; compiled verbatim
ORIGINAL: 0x0064A123 ?crt_init@@YAXXZ 0x0064A123-0x0064A130 EXCLUDED S1
                                  deliberately not decompiled; the token
                                  cites the ground in docs/EXCLUSIONS.md
ORIGINAL: 0x0046FB10 ?g@@YAXXZ 0x0046FB10-0x0046FB40 BYTE_EXACT
                                  RATCHET CLAIM: this was proved to
                                  recompile to the shipped bytes, and
                                  `--check` fails if it stops
```

`BYTE_EXACT` composes with `FILE` in either order, and it is the ONLY verdict
ever written into the tree. It is a claim, not a status field: every other
tier — MISMATCH, NO_COMPILE, MNEMONIC_ONLY — is measured on demand and
recorded nowhere, because a status field in a comment goes stale the moment
someone edits the body and is believed anyway. The installed `recover record`
command adds a token only for a body it measures; `--record-matches` belongs to
a retired command. Existing tokens preserve restoration obligations even when
structural work temporarily stops reproducing them.

The lookbehind matters: `PROVEN-AGAINST-ORIGINAL: 0x...` provenance
comments end in this spelling and are not map entries.

## Assembler sources

A MASM-dialect `.asm` source (assembled by ML 6.11d; see README "Building") carries
the same grammar with `;` comments: `; ORIGINAL: ...`, `; symbol    ...`,
`; TRIED: ...` mean exactly their `//` spellings. The reader respells each `;`
comment as `//` line for line before parsing, and the claim writer respells
only the lines it changes or adds back to `;`. There is no second grammar.

Give each marker an explicit `symbol` fact naming the procedure's emitted
(mangled) spelling. A body marker owns its text up to the next marker; FILE
mode works as in C++. Procedures sharing one assembler segment are measured from
their symbol to the next procedure symbol in that segment. Only an assembler
host may be compared inside a writable code section such as `_SELFMOD`; a
compiler-hosted mapping there is still refused. Each assembler source needs an
explicit `unit_flag_sets` recipe in `recovery/project.json`.

## Original layout interpretations

Place evidence-backed layout expectations beside their owning C++ declarations:

```cpp
// RECOVERY_MEMBER: v1 Window flags_ 0x4 0x00401000
// RECOVERY_MEMBER: v2 Window timer_ Timer 0x8 0x00401000
// RECOVERY_MEMBER: v3 Window canvas_ Canvas* 0x10 0x00401000
// RECOVERY_MEMBER: v4 Window panes_ Rect[2] 0x18 0x20 0x00401000
// RECOVERY_BASE: v1 Window BaseWindow 0x0 0x00401000
```

A class (owner or type target) may be a template instantiation spelled as
CodeView names it, without spaces: `ClassList<JackalVoiceRx>`.

These are illustrative identities. The final address anchors original evidence;
do not create expectations from current compiler observations alone. Member v1
requires only an offset, v2 also requires an embedded class value, and v3 requires
an ordinary pointer to the named class. In the CodeView 5 backend, v3 checks a
32-bit near pointer and its unqualified class target, not qualifiers, ownership,
lifetime or complete ABI. References, integers, arrays and other class targets
cannot satisfy it merely by occupying the same bytes. Unsupported type encodings
remain unknown. `recover tasks check-layout` reports offset and type results
separately; partial layout success does not establish full structure.

Member v4 requires a one-dimensional array of the named class. Its additional
fields are the positive decimal element count in brackets and the total byte
extent after the offset. The example declares two elements occupying 0x20 bytes
at offset 0x18. Element type, count, byte extent and offset are checked separately;
the original indexed accesses/bounds must establish these inputs independently
of the candidate compiler. Missing complete element storage remains unknown.
This does not prove qualifiers, initialization, lifetime or bounds-safe behavior.

Changing/removing an interpretation preserves its historical review obligation.
Old versions remain readable for that history, not as alternative ways to waive
an established type requirement. No layout annotation banks a byte claim.

## System import bindings

`// RECOVERY_IMPORT: v1 <emitted-pointer-symbol> <DLL> name:<export>` binds a
source SDK import to an explicit dependency identity. Use `ordinal:<decimal>`
instead of `name:<export>` for an ordinal import. The pinned image supplies the
slot address; do not duplicate it in annotations or hardcode it into C++.
This is separate from an `ORIGINAL` function marker: an import slot is not a
recovered application body. Place the annotation near the relevant declaration
or use, outside another function's marker facts. The package README describes
the strict resolver and its remaining link/ABI limitations.

## Historical lesson syntax (read-only seed context)

The reader preserves existing LEVER/TRIED notes losslessly. The convention below
describes those historical comments, not instructions to add new run logs to
source. Current discoveries and decisions use task history; reproducible scores,
listings and attempts are recomputed or cached. Essential accepted structural
facts belong in source. See `recovery/WORKFLOW.md` for that boundary.

Two tokens, read only from the comment run immediately after a marker, so the
same words in prose further down a file are not a claim:

```
ORIGINAL: 0x005E3650 BYTE_EXACT
LEVER: jl/jge  flipped the `if` condition and swapped the arms
```
```
ORIGINAL: 0x0055B760
TRIED: plain immediate; named local; const; x|0xFF;
           register storage; a 1-bit bitfield
```

**They carry different durability, and that is the design.** A `LEVER` sits on a
body that MATCHED, so its divergence is gone and the fingerprint is historical —
it must be written down or the lesson cannot be filed against anything. A
`TRIED` sits on a body that has NOT matched, so its divergence is still live
and the key is **measured rather than written**: a key that is never written can
never be stale. An indented comment line with no token of its own continues the
line above.

**Both are self-refuting, which is what earns them a place under "state is
measured, not claimed".** A `LEVER` is already covered by the ratchet: the body
must keep reproducing. A `TRIED` fails the moment its body *does* match, so
a wall cannot quietly outlive its reason — it must be promoted to a `LEVER` with
its fingerprint, or deleted. There is deliberately **no `WALL:` token**: a wall
is `EXCLUDED S<n>` with its ground in docs/EXCLUSIONS.md,
or it is a long `TRIED` list, and nothing in between. One marker carrying
both "I stopped" and "nobody should try" is the trap that got a `static_assert`
migration reverted.

No automated check enforces historical LEVER/TRIED placement. A stale historical
note is not a refusal to recover the body or a current measurement.

`// EXTERN-SYMBOL LEVER:` is a different, older convention that appears inside
recovered bodies; the anchored grammar above does not read it.

**Body state is derived from source text, not recovery acceptance.** The only
declared state is EXCLUDED, because exclusion is a decision. `recover inventory`
reports source and seed body states separately: `placeholder` identifies absent
or explicitly unfinished bodies; `implemented` means a body is present, not
that its behavior or C++ structure is correct. Historical byte obligations are
separate and must be remeasured. Neither body presence nor byte matching alone
establishes completed recovery.

Prose stays as ordinary comments around the marker; the parser keys only on
the marker line. Layout is free: one function per file or many per file,
anywhere under `game/` and `libs/` — the scanner is decoupled from organisation by
construction.

## Working copies

`libs/uv/unrecovered/` holds working-copy units materialised by the retired
scaffold route; they are verification artifacts, not product source, and are
not build inputs. They are seeds for ownership-scoped recovery, not a mandatory
source form. Reconcile mappings and callers when establishing a product home;
do not copy a scaffold merely because the old workflow did so.
`uv run recover inspect <addr> --in <seed-file>` reads an old copy when it is
the best starting point. Ambiguous selections list the exact source/seed hosts.

## Native diagnostics and recording

```
uv run recover inventory              # source and seed populations
uv run recover inspect <addr|name> --image <image> --callers
uv run recover measure <addrs...> --image <image> # read-only current spellings
uv run recover tasks variants <task> --image <image> --deck <deck.json>
uv run recover record <addrs...> --image <image> # measure AND stamp annotations
uv run recover prepare                # generate fresh compiler recipes
```

Historical byte measurement goes through `match_recovery.source.asm`: the pinned image on one side, the
record's unit compiled by VC6 on the other, several flag sets compared, and
the best answer kept. Task variant decks score authorized private source overlays
against a baseline and damage control. Without VC6, Wine, or the pinned image the commands
print the reason instead of guessing. This comparer masks relocations and does
not prove target identity or C++ structure; the strict framework checks remain
distinct from historical masked measurement. Claims retain restoration obligations during
structural work. Never hand-edit them or automatically revert a justified
structural change merely to avoid a temporary regression.

**THE RATCHET IS `recover check`.** It reads the claims in the source, recompiles
every one against the pinned image, links the tree, and fails by address and
file if a claim stops reproducing. Source-history identity coverage protects
removed obligations; no persisted claim count remains. Only `recover record` writes the token, it stamps
only what it measured, and nothing ever removes one but a deliberate source
edit visible in the diff. The recorder no longer offers `--demote`, weaker
claim grants or withdrawal. Existing SEMANTIC annotations remain historical
instruction-shape obligations and are still checked; they do not establish
completed recovery.

Recording refuses missing or unverifiable historical obligations before compiling.
`recover check-claims` compares original identities and requirement strength with
the configured immutable source-history baseline. A rename or rehome does not
lose identity; replacing one claim with another at the same count fails. The
baseline revision is a history-scope decision, not another claim ledger. New
source tokens still require fresh measurement by the binary gate. Recording
preserves historical notes and source bytes;
its publication guards and interruption limits are described in `recovery/README.md`.

## Drift

There is no second catalogue left to drift against: the annotations ARE the
map, so drift is checked by re-measurement rather than by comparison with an
export. `recover inventory` separates product-source candidates from historical
seeds without claiming either is buildable. `recover check-mappings`
checks full relative source identities, build hosts and claims contradicted by
configured forwarder macros. Alternative seeds are reported separately; they are
not production owners or fresh proofs. An explicit product binding can retain
same-span seeds when it carries all their historical claim obligations too.
The mapping checker reports that owner without deleting or promoting seeds;
matching checks still remeasure claims. Conflicting spans, multiple product
owners or claims carried only by a seed require reconciliation.

## Migration — done 2026-08-09

The whole tree was migrated in one guarded pass (a flag of the retired
status tool): 1,607 files rewritten, every rewrite proven comment-only (code
content identical) and address-set-preserving before anything was written;
the full VC6 re-measurement preserved every tier; the build rebuilt clean.
The legacy spellings (`Original Offset:` blocks, the inline trailing and
opening-brace forms, the two `src/recovered/` header styles) are still
RECOGNISED read-only and flagged `deprecated`, and the package's tests pin
the convergence invariant: no deprecated spelling may remain in the source, and
the writer emits the marker on every new file.
