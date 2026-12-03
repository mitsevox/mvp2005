# `ResetTaskOptionsAndRefreshAssignments__17cFielderAIPrivateiP17FielderTaskRecord`

GV4E69-rev0, pinned ProDG 3.9.3 and the existing fielding profile.

- The direct stores emitted 18 instructions with 55.6% instruction similarity
  in declaration order, counter first, flags last, with chained zeros, and in
  the order used by the existing first-task reset. The last form scored
  49.61111% in the private object diff.
- The shared reset gives 18 instructions and 83.3% instruction similarity.
  The retained source scores 76.8333% in objdiff. The scheduled writes and zero
  register differ, and the call reaches the same assignment refresh.
- Reusing the inline in the existing count-guarded first-task reset reduced
  that routine's instruction similarity from 66.7% to 33.3%. Its existing
  body stays in place.
