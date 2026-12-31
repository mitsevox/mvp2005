# Target configuration and evidence records

`config/targets.json` lists every target (schema 1, the shape the progress site reads), `config/site.json`
holds the game's presentation and `config/ci-targets.json` maps changed paths to the targets they affect.
Each target's build inputs live in `config/<target id>/`: for a decomp-toolkit project these are
`config.yml`, `splits.txt`, `symbols.txt` and `build.sha1`. Symbol and split files are toolkit inputs, not
recovered names or source boundaries; claims about either belong in `evidence.tsv`. Each target's `README.md`
declares its evidence regime (A own debug data, B sibling debug data, C the binary only) with the inventory
that justifies it; reviewers hold `inferred` names and edges to that regime: reasoned in the evidence
column and uncontradicted by the target. The regime decides whether an inferred edge is accepted, not its grade:
an edge is `exact` only when evidence establishes it. Type and field rows still cite the loads and stores that show
each offset.

## Evidence records

Each target keeps curated claims in `config/<target id>/evidence.tsv`. Record one claim per row and add
rows when they support a source or configuration change. Keep bulk tool output and experiment histories
outside public Git. `python3 tools/evidence.py check` enforces the format below.

What earns a row is a claim a person or agent made that a reviewer must be able to challenge: an
`inferred` name, a `unit` boundary, a `type` or `field` layout read from loads and stores, a `compiler`,
`source-form` or `linker` claim. Tool output (symbol extents, debug names, signature hits) is one row per
tool run, not one row per hit: kind `unit-anchor` or `name`, origin `related` or `signature`, the subject
names the tool with its inputs and revision, and the evidence is the path of the regenerable report.

| Column | Meaning |
| --- | --- |
| `kind` | `name`, `function`, `data`, `unit-anchor`, `unit`, `type`, `field`, `external`, `compiler`, `assembly`, `source-form` or `linker`. |
| `start`, `end` | Target virtual addresses as `0x` plus eight upper-case hex digits; range ends are exclusive. Use `-` for unknown or inapplicable addresses. |
| `subject` | Symbol, source path, type or field concerned. Neutral address labels do not claim original names. |
| `origin` | `target`, `signature`, `related` or `inferred`, as defined below. |
| `start_boundary`, `end_boundary` | Independent edge claims: `exact`, `provisional`, `open` or `-`. |
| `evidence` | A concise, reproducible locator and explanation of what it establishes and what remains unknown. |

`target` means the claim is directly present in the target's symbols, debug information, text or bytes.
`signature` means a named tool signature supplied it. `related` means it comes from another identified
build. `inferred` means interpretation of the code. A matching body from a related build does not by itself
establish the target's original name or source file.

For a `name` claim, `target` requires explicit target name evidence; behavior alone belongs under
`inferred`. Record the function's extent in a separate `function` row so a name claim cannot silently
establish its boundaries. Types and fields likewise need their own evidence.

Edge claims other than `-` belong to `function`, `data`, `unit`, `assembly` and `linker` rows. `exact` means evidence establishes that edge. `provisional` means a candidate edge still needs
confirmation. `open` marks an anchor with the true start at or before it, or the true end at or after it.
Use `-` where no edge is claimed. Two `unit` rows that meet share one edge and grade it alike
(`tools/evidence.py check`). A `unit-anchor` identifies evidence of a source path, not a unit's extent
or ownership of neighboring functions.

Evidence must be usable by another contributor: identify target addresses and observations, or a
reference's revision/hash and symbol or record. Include a tool version and signature identifier for
signature claims. A local absolute path or an unexplained score is insufficient.

These records describe evidence, not matching progress or approval. Changes to executable symbols and unit
splits require corresponding evidence and the contribution review passes. Review findings, tested revisions
and the owner's acceptance remain in the PR.

## Constant check exceptions

`tools/literal_check.py` compares every function the progress report counts as exact. A function it
cannot compare, because of a limit of the check rather than of the source, is listed in
`config/<target id>/literal_exceptions.tsv`: a header line `unit`, `function`, `reason`, then one
tab-separated row per function, none empty. Reviewers treat a row like an evidence row. The check fails
on a listed function that it compares again or that is no longer exact, so the file only holds current
limits.

## Leftover data

`config/<target id>/leftover_data.tsv` lists the strings and constants that EA's linker kept of functions
it dropped, for the units that need them ([fidelity.md](../docs/fidelity.md) rule 4). One tab-separated
row each: `unit`, `section`, `kind`, `start`, `end` and `reason`, in address order. A `leftover` row's bytes are
copied from the original executable when the unit is built; a `filler` row (`start` = `end`) marks 4 bytes of
alignment that our object has only while the leftovers are missing. A `shared` row is a text that our code
reads too, but that the original has earlier, where an inline of a header had it first: our own copy moves
there, and nothing is copied from the original. A `room` row is variables of `.bss` or `.sbss` that no code reads: our
object leaves their room, and there is nothing to copy. `python3 tools/leftover_data.py check`
checks the list, that each row covers whole objects of `symbols.txt`, and that no instruction forms an
address in a `leftover` or `room` row and no data points into one; the build runs the same checks. A unit
that is not `Matching` has rows only for a section whose other bytes are all ours and right, and the build
checks that too. `check` also prints how many bytes each unit copies, how many are room, and which functions
its built object does not have.
Reviewers treat a row like an evidence row.
