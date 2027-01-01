# Fidelity: writing it the way EA wrote it

Owner decision, 2026-09-30 (green-lit as proposed; calibration tweaks green-lit the same day).
Applies to every game unit from now on. Library imports (the units in
`config/GV4E69-rev0/imported_units.tsv`: SDK, SN runtime, nfsmw SND) are exempt (owner,
2026-12-01): that code is upstream's and keeps upstream's form with a provenance note, including
upstream's own fake-match spots and comments.

**The one-line version:** write it the way an EA Canada dev in 2004 would have, and make every
deviation from that visible. The byte match is the floor, not the goal. A unit is judged by a
hostile reader who assumes it is AI slop until the code proves otherwise (section 8).

**The fidelity order:** (1) EA's own form, 32-bit habits and all (a `// port:` note marks a hazard
for a later PC port; the decomp never bends the C to suit one); (2) when several forms are
plausible, the one that matches, with its reason in `evidence.tsv` (rule 4); (3) when no plausible form
matches, a small fake match within the limits below, labelled; (4) when that does not do it either, the
function stays unmatched and the original assembly stays linked. Nothing ever changes what the game
does to satisfy the compiler.

**Fake matches (owner, 2026-12-27; replaces the ban of 2026-12-01).** Telling EA's code from a fake
match is an educated guess, and the test is plausibility: could a dev at EA have written it this way?
If yes, it is not a fake match, even when it was picked because it matched. If it is something no one
would write except to force the bytes, it is a fake match. A few such lines may close out a function
whose plausible forms have been tried, to get a register or an instruction to land. The limits:

- **Nothing egregious.** No pragma or attribute for one function, no heavy coaxing of the compiler, no
  juggling of flags. Heavy coaxing is a body rebuilt around the compiler, or tricks stacked on each
  other: a fake match is a line or a few in a body that otherwise reads as EA's.
- **The least odd form.** Of the forms that match, the one that takes the fewest odd lines and claims
  the least about the game. A line that does nothing claims nothing; an invented setting or an
  invented default does.
- **Labelled.** `// FAKEMATCH:` stands on the line above the odd lines and says in a few words what they
  are for: `// FAKEMATCH: the value goes through r0 on its way to the call.`
- **Recorded.** Its `source-form` row (rule 4) starts with `FAKEMATCH.` and gives the best plausible
  form and its score. The function's page in `docs/tried/` stays, so that EA's own form can still
  replace the fake one.

What stays banned with a label too is listed in rule 4. Inline assembly is allowed only where evidence
shows EA wrote that code in assembly.

**The reference file** is `src/common/geomlib/geomgroup.cpp` with `geomgroup.h`, `geom.h` and
`src/realcore/realmath.h`. It was matched in the pilot (PR #47, "Bad" below) and redone to these
rules (PR #49, "Good" below; hostile review REDO before, SHIP after). When in doubt, do what it does.

## 1. Evidence decides

The ranking, strongest first:

| Tier | Source | Examples |
|---|---|---|
| T1 | EA's own text in the binary naming the thing itself, or the debug data on MVP's own disc (a separate library, not `main.dol`; regime B, `config/GV4E69-rev0/README.md`) where the matched code's offsets confirm it | assert and error strings, djb2 type IDs, reflection member names (`docs/names.md`); the DWARF in the disc's `libmatd.a`, a library built from the same headers (`COORD4`, `MATRIX4`, `ViewPort`; `docs/disc-inspection.md`) |
| T2 | EA's name from a related build, confirmed by the code; or a name the compiler fixes | `IsSphereInView` (ge/moh maps at MVP's address); DWARF from GoldenEye, MoH EA, nfsmw (`docs/reference-builds/`) |
| T3 | Read from the code, a file name, or a convention learned from units already matched | `UpdateBounds`; `GeomGroup` (from the file name `geomgroup.cpp`) |
| T4 | Judgment: the code does not settle it | `keepPrevious`, the second argument of `Transform` |

A file name alone (an assert's `__FILE__`) places a function in a unit; it does not name a class
or function. A class named only from its file name is **T3**, not T2.

Every name **and every type** gets a row in `config/GV4E69-rev0/evidence.tsv` (the kit's format,
`config/README.md`): kind `name` (functions, methods, globals, parameters, locals), `type` or
`field`; `start` is the symbol's address, or `-` for a name with none of its own (a type, a member,
an inline); origin `target` only for evidence read from `main.dol` itself (its strings, type ids, bytes),
`related` for T1 read from the disc's libmatd.a DWARF and T2 read from a related build (regime B,
`config/GV4E69-rev0/README.md`), `inferred` for T2 fixed by the compiler, T3 and T4. The evidence column starts with the tier and its codes
(`T3 (E6). ...`), then the reason; for a member or inline filed under its class, it names the
class's vtable. A T4 row's reason starts with `guess:`; the comment still states only what the
code shows. `name_sources.tsv` is the frozen log of the rows written before 2026-12-01 (it keeps
their previous names, authors and dates); new rows go only in `evidence.tsv`.

- Good: `keepPrevious` with a T4 row ("guess: GeomCone copies one 4-float block aside when set"),
  and a comment that says only that.
- Bad: the same name with a T3 row and a comment that states "keeps the previous position" as fact.

Quote EA's strings exactly as the binary spells them (`C:/mvp2004/...` and `/mvp2004/...` are
different strings). A `#line` path is proven by the build; any other quoted path is copied from the
binary, never from a summary doc.

## 2. EA's vocabulary, not ours

Use EA's real types (math, containers, allocators), EA's macros (asserts, MIN/MAX, whatever the
references show) and EA's naming style, taken from the DWARF builds and the FIFA/UEFA maps. C++ as
GCC 2.95 takes it: no `nullptr`, `auto`, `static_cast` habits, templates EA did not have, or
`std::`. Use `0`/`NULL` the way EA's headers do.

- Bad (#47): `virtual void Transform(const float* matrix, bool keepPrevious);` and
  `Clone(const float* scale)`. Nobody at EA passed a 4x4 matrix as a bare `float*`.
- Good (#49): `Transform(const MATRIX4* matrix, bool keepPrevious)`, `Clone(const COORD4* scale)`,
  with EA's realmath type names from the maps (`src/realcore/realmath.h`).

## 3. Types before volume

Build the shared type layer before mass decomp: EA's math types, the `Geom` class family, the
allocator and assert hosts, from the reference DWARF and the maps. A unit that needs a type that
does not exist yet adds it to the shared header first (with its evidence row), never a local
stand-in. A header type says where its name and layout come from in one line.

Look a type up in MVP's own DWARF first (`tools/research/dwarf_lookup.py`, `docs/disc-inspection.md`):
where it has the type, declare it as it says: every data member and static member, in the form it
shows (an unnamed struct behind a typedef has no constructors). Inline member functions whose
bodies it does not record may be left out, said so in the header. A form it rules out is not used,
even if it matches; the functions that need it stay unmatched. A type or helper of our own is
judged by the plausibility test (rule 4): one an EA dev could have written (a small class with a
float constructor, the habit GeomPlane shows) is allowed, with its reason in `evidence.tsv`; one no code needs
except to force the bytes (a pass-through around a constructor that could be called directly) is a
fake match, and its limits and label apply. When no build with debug info gives a type's layout, the type still ships under EA's name, with
the layout marked unknown: declare only the members matched code reads, say so in the header, and
tag the guessed member names T4. Leave a type incomplete (`struct MATRIX4;`) until a matched unit
reads it. The layout is replaced when a DWARF build turns up.

Why: every file written against placeholder types gets rewritten when the real type arrives.

**Where shared code goes:** EA math types and their inline helpers (vector add, dot, cross, copy) go
in `src/realcore/realmath.h`; a module's own types and inlines go in that module's header
(`src/common/geomlib/geom.h` for everything geomlib shares, the class's header for its own).
Never in a `.cpp` and never duplicated. **C library headers** come from one place,
`include/libc/`. If a declaration game code needs is missing there, add it to that header with
newlib's prototype (SN's C library is newlib 1.8.2, `docs/sdk.md`); never a stub header elsewhere
(`src/math.h`). Note: `include/libc/math.h` came from re4 and its `sqrtf` is a CodeWarrior-style
inline; check what EA's code calls before relying on it.

## 4. Plausible, or labelled

A source shape chosen because the codegen needs it is allowed without a label only when an EA dev could
plausibly have written it. It may well be what EA wrote. Its codegen reason is recorded, but not in the
source (owner, 2026-12-01, following the wiki: source comments say what the code does in the game;
matching reasons, scores and compiler experiments go in `evidence.tsv` or the PR). One
`source-form` row per shape in `config/GV4E69-rev0/evidence.tsv`, origin `inferred`, its extent the
function or functions that need it, its subject the shape and file, and its evidence the natural
form that was tried, what it emitted and what this form fixes.

A shape no dev would write except to force the bytes is a **fake match**. It is committed only within
the limits in the fidelity order above, under its `// FAKEMATCH:` label (owner, 2026-12-27). The label is
the one matching reason that belongs in the source; the rest stays in the row. Outside those limits the
function keeps its best plausible form and stays unmatched, and the attempt goes in the tried-ledger.

Counting: an **unexplained** forced shape (no `source-form` row, or a row that only says "needed
to match") means REDO, and so does a matching reason left in a source comment. Explained shapes are
a signal, not a cap: the reviewer reports the unit's `source-form` row count, and a high count only
triggers a second look at whether a more natural form exists. The reviewer reports the count of
`// FAKEMATCH:` labels beside it.

**Only as a labelled fake match:** small lines that do nothing. A redundant test
(`if (x == K) return K; return x;`), a local that nothing reads, a start value that is always
overwritten, a meaningless temporary (`int tmp = x; use(tmp);`), a value stored back into its own
variable, a choice whose arms give the same value, aliases and bare blocks that exist only to order
loads and stores, and inline helpers invented to push the compiler (a pass-through that no other code
would call, around something that could be called directly).

**Banned outright, with a label too:** pragmas and attributes for one function, flags changed for a
match, raw offsets (`*(float*)((char*)this + 0x30)`), casts to a type the value is not
(`(const COORD3&)base` where `base` is a `COORD4`: reinterpreting memory to steer codegen), inline
asm without evidence that EA wrote that code in assembly, register variables or `register` hacks,
`goto` as a match trick, and large dead code: a block or a whole function that never does anything,
kept for its bytes.

**Stand-in for unused classes** (owner, 2026-12-31: "Allow it for these 12 only"). One file has invented
code, `src/linkonce/unused_classes.cpp`, and its first line says that it is not EA's. EA's linker dropped
the code that made objects of nine classes and kept the classes' virtual functions and tables, which GCC
only writes for a file that uses the class. The file makes one object of each class, and
`tools/linkonce_pool.py` and `tools/linkonce_vtables.py` take exactly these from it: the destructors of
`LivePlayEnum`, `cUnusedInterface`, `cHeapRegistry`, `cTokenizedCommand`, `cTokenizedCommandList` and
`cOwnedArrayStoragePair`, `Allocate` and `Free` of the three allocators in `heapregistry.h` (12 functions,
788 bytes), and the nine classes' tables. The game does not link the rest of the file. The classes are
EA's and stay under every rule here; only what makes the objects is invented. This is no precedent: the ban above
holds for everything else, and another class, function or table in that file needs the owner's decision.

**Data of dropped functions** (owner, 2026-12-22). EA's linker dropped the functions the game never
uses but kept their strings and constants, in every game object. Their source is gone, and a
function invented to make them is dead code kept for its bytes, so it is banned. A data section that is
otherwise complete may have them copied from the original. Each piece is a row in
`config/<target id>/leftover_data.tsv` that says what it is, reviewed like an evidence row.
`tools/leftover_data.py` inserts the listed bytes when the unit is built:

- It never replaces a byte our C compiled. The one thing it removes is a `filler` row's 4 zero bytes,
  alignment our object has only because the leftovers before it are missing.
- Each row covers whole objects of `symbols.txt`, so none is a piece of a table that code indexes.
- The build fails if an instruction in `main.dol` forms or uses an address inside a row, or a word of
  its data points into one. The search follows addresses through registers, base registers included, on
  every way through a function.

- A `shared` row (owner, 2026-12-23) is for a text that our C does make, but later in the section.
  GCC writes each text once, where the file first has it, and here a dropped inline of a header had
  it before our code. The tool moves our own copy to that place. It fails unless the same
  instructions read the text in `main.dol` and in our object.

- A `room` row (owner, 2026-12-26) is for variables of `.bss` or `.sbss` (the common block included) that no
  code reads. These sections have no bytes in `main.dol`, so nothing is copied: our object leaves the room, so that the variables behind it stand
  at their addresses. Objects of `symbols.txt` must fill it from its start to its end. In a unit that is
  not `Matching`, every other variable must be ours, with its address and size in `symbols.txt`. The
  progress report counts the room with the section, as it does copied bytes, so the pull request says
  how many bytes it is.

A unit that is not `Matching` may have rows too (owner, 2026-12-25), but only for a section in which
every other byte comes from our own C and is the original's. The game still links the original there, so
the tool compares those bytes itself, and where each pointer leads, and fails the build on a difference.
(A shared text read in a function that is not exact yet must be read in that function, not by the same
instructions. Where a table without a name points to a shared text, the tool checks the pointer itself:
its place in the table and the text it leads to.) So the rows are the last step of a section, not a way
to start one.

A string, constant or variable that our C should have made is never listed: find the source form. A
function that is written can own a static that nothing reads. The bytes the progress report counts as
data include the copied ones, so a PR that adds rows says how many bytes it copies for each unit, and
names the functions of an unfinished unit that our object does not have yet: data that only such a
function names can look like a leftover (`python3 tools/leftover_data.py check` prints both).

**Partial units.** A unit can land with some functions not yet exact (its object stays
`NonMatching` in `configure.py`, so the game still links the asm). Every rule here applies to the
non-exact functions too, and the hostile review covers them. Their C is the natural EA form at its
best score; scaffolding written only to chase codegen is left out (the attempt goes in the
tried-ledger, below), and so is a fake match that does not make its function exact. Every function whose
C is committed is named and commented in that commit, exact or not: `strip_unused` needs the name
in `symbols.txt` to score it, and "exact means named and commented" forbids an unnamed exact
function, not a named inexact one. The name meets the same evidence standard.

**The tried-ledger.** Every function whose C is committed but not yet exact, or exact only through a
fake match, has
`docs/tried/<symbol>.md` (the mangled
symbol, as in `symbols.txt`, or the type it is about): every attempt with its score from
`tools/match/trial.py` or objdiff. Read it before working on that function; never repeat a listed
attempt unless it adds something new; add your attempts in the same PR.

- Bad (#47): `GeomBox::Enclose` as six `if (!(mMin[0] <= box.mMin[0]))` with a paragraph on
  `cror`/`bso`, and no sign the natural form was tried.
- Good (#49): the same six ifs on `COORD4` members with one reason, measured without
  `-ffast-math`: "only `!(a <= b)` gives the cror/bso branch around each store; `a < b` and
  `a > b` branch with ble/bge, and `x = MIN(x, y)` stores unconditionally". The macro was tried
  first; the row said so. Superseded by the next bullet.
- Better (2026-12-01): the branch turned out to come from a missing flag, `-ffast-math`; with it
  the plain `a > b` matches, so the negated form and its row went. A form needed at every site of
  one idiom is a sign to test the flags before writing a row.

## 5. Consistency

Once a pattern exists, it is used the same way everywhere, or the exception is explained.

- Bad (#47): `Child(i)` in `CopyFrom` and `SetScaled`, `mChildren[i]` elsewhere, with no reason given.
- Good (#49): one `source-form` row for `Child(i)` in `geomgroup.h` says which functions need which
  operand order, so the split is explained once.

## 6. Honest unknowns

Pads and offset-named fields (`mPad10[0x20]`, `mUnk34`) are allowed while a class is in progress,
and only over bytes whose layout is unknown: a member whose name, type and offset debug data (the
disc's DWARF) gives is declared, whether or not matched code reads it. For a type with no debug
data, rule 3 holds: declare what matched code reads. Each pad has its own comment saying what is
unknown about it.
The class says "In progress" in its comment. A class is **not done** until they are gone; a unit
that only touches known fields can still be DONE.

**Placeholder names (owner, 2026-12-01).** The same holds for classes and functions. One whose
role is not known yet may be named by its offset or address (`cAIManagerUnk8`, `cFielderAIUnkC4`,
`Unk801D7FCC`, `GetUnk28`), a name nobody can mistake for a claim, with a T4 row. A descriptive
name the code does not settle is a guess and needs its T4 `guess:` row like any other (rule 1).
A name that says that nothing uses the thing and then counts (`UnusedQuery7`, `gUnusedLoopWord1`) is a
placeholder too: that it is unused is a fact, and the number stands for a role nobody knows.
So placeholders are not forgotten, every placeholder class and function is listed in
`docs/placeholders.tsv`. `python3 tools/placeholders.py check` fails CI when that list is out of
date, so a PR that adds or removes one shows it in its diff, with the count. Run
`python3 tools/placeholders.py write` to update the list. A class is not done while it, or a
function of it, still has a placeholder name.

- Allowed (#49): `char mPad10[0x20];` in `Geom`, because no matched unit touches 0x10..0x2F yet.
- Allowed: `cAIManagerUnk8`, for as long as the role of the member at 0x8 was not read, listed in
  `docs/placeholders.tsv`. It is `cAIPitchState` now.
- Not allowed: naming those bytes from a guess to make the class look finished.

## 7. Comments explain why, never narrate

A short intent line per class and function: what it is for in the game, units, what 0/NULL means,
side effects. Never "this function does X by doing X". Never a claim the code does not show, and
no hedging ("probably", "seems"): the evidence row carries how sure we are.

- Bad: `// Loops over the children and calls Transform on each, then calls UpdateBounds.`
- Good: `// Moves every child to world space; the group's bounds follow its children.`

## 8. What the hostile review reads this guide for

Game units go through CONTRIBUTING.md's tiers and hostile-review checklist like any other source;
this guide is what its Source fidelity, Types and layouts, Names and Comments rows are read
against here. It covers every function whose C is in the PR, exact or not. Besides the unit's
source, headers, asm and `evidence.tsv` rows, give the reviewer the binary's strings for the
unit (its `__FILE__` paths and messages), its `splits.txt` entry and `filemap.tsv` row, its
`configure.py` flags, the reference-map names at its addresses (`config/GV4E69-rev0/refnames/`)
and `tools/research/dwarf_lookup.py` output for every type its headers declare.

What fails here, beyond the general checklist:
- a banned trick (rule 4), a forced shape with no `source-form` row or a row that only says
  "needed to match", or a matching reason, score or compiler experiment in a source comment other than
  a `// FAKEMATCH:` label: REDO;
- bare `float*`, `float[3]` or `int` standing in for an EA type, modern C++ GCC 2.95 would not
  take, or hand-rolled code where EA used a macro (rule 2);
- a fake match (a shape no EA dev would write except to force the bytes) that has no `// FAKEMATCH:`
  label, goes past the limits in the fidelity order, or stands where a plausible form or a less odd one
  matches: REDO. One inside the limits, labelled and recorded, is not a finding;
- a member the disc's DWARF gives that is left out or padded over, or a form the DWARF rules out
  (rules 3 and 6);
- a T3 or T4 name where a reference map gives a name at that address that the code confirms, a
  signature that differs from the mangled one, a T2 rating on a file name alone, or a quoted EA
  string spelled differently from the binary (rule 1);
- a unit that is not one of EA's objects, whole, as `filemap.tsv` places it (a library EA built as
  one translation unit is one object: `docs/filemap.md`); a split past an open
  map edge without the top comment citing what places the edge; a flag a unit uses with no
  measurement in `docs/compiler.md`;
- a pattern used two ways with no explanation (rule 5), or narrating or hedging comments (rule 7).

## 9. `#line`

Allowed, as a documented convention: EA's asserts pass `__FILE__` and `__LINE__`, and rebuilding
EA's blank-line layout by hand says nothing about intent. Rules for it:

- The first `#line` in a file sets EA's path exactly as the binary spells it:
  `#line 75 "/mvp2004/source/common/geomlib/geomgroup.cpp"`.
- Later ones give only the number, directly above the assert that needs it.
- The file header says once that `__LINE__` values are EA's, set with `#line`.
- No `#line` anywhere else (not for layout, not for anything but a value the binary holds).
