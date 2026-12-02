# Script control-track activity

The two control tracks short-circuit when their selected frame is active. The explicit pair of guarded reads measured 77.304344% in objdiff. Using the same frame query as IsTrackActive measures 84.13043%. The target materializes zero at the negative index exits before its conditional return, while the compiler merges those exits into the short-circuit branch structure.
