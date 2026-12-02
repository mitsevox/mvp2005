# SNDplaysetdef

Retail GV4E69-rev0, 0x803A9204, using the pinned SND ProDG 3.9.3 profile.

Writing fields individually in their declaration order yielded 56.227272% in objdiff and 23 instructions against 22. Grouping the gain defaults and the zero settings reduced the compiled body to 22 instructions and raised the report to 59.863636%. The normalized comparison scores those forms at 13.33% and 40.91%, respectively. Separate grouped assignments scored 27.27% normalized and chaining only the zero settings scored 36.36%. The retained source gives the documented record its full gains, centered bend and key, unity rate multipliers, and open filters. Scheduling of its stores remains unresolved.
