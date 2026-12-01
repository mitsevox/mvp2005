# GeomCone::SetScaled (0x802E247C)

**95.7% (2026-12-01, geomlib lane)** with CopyFrom's form. The destination reference that made it exact was rejected as a fake match in review (`CopyFrom__8GeomConePC8GeomConePC6COORD4.md`).

**Not exact again (2026-12-01): 95.7%**, as CopyFrom (`CopyFrom__8GeomConePC8GeomConePC6COORD4.md`): the exact form was a fake match, removed. Solved on 2026-09-30 before that. What
follows is the history before that.

Committed: 78.2% (objdiff), the four-component form. The 95.7% forms need the banned
`(const COORD3&)` cast or a COORD4 built on COORD3, which the COORD4 layout check undid
(2026-09-30). The same miss as CopyFrom (the scaled-base copy), with the same attempts
and scores: see `CopyFrom__8GeomConePC8GeomConePC6COORD4.md`.
Also tried here: moving `mLength` after the radii (worse).
