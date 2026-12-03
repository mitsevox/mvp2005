# ClearTeamPitchFlags

Target GV4E69-rev0, 0x801BB0C8–0x801BB0F4. Both team records share the
same 0xE64 stride. The reset clears the 32-bit marker at +0x10C in each
record before entering the pitch decision path.

Direct indexing gives 10 instructions against 11, at 85.71% instruction
similarity. The compiler combines the second record's adjustment with
the store displacement. The first store and the repeated load of the
team list match. This form measures 90.818184% in the ai_all object report.
