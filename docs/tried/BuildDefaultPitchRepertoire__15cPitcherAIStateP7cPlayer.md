# Default pitching repertoire

GV4E69-rev0 at `0x8023135C`. The no-profile path creates two pitch records for the current
side and adds them in order. The direct field assignments and the two by-value calls score
79.831856% in the pinned objdiff report. The compiled calls share one copy area on the stack.
The target uses separate areas and retains the record base across construction. Keep the
direct defaults and the comparison result.

Exact (100% objdiff) with one `const float rating` for the three 0.01 values and the two scores stored through inline setters.
