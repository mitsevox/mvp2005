# GetClubHappiness (0x80551210)

What a player's club adds to his happiness, kept for as long as many players of one club are asked
about. Exact since 2026-12-27 through one labelled fake match, a pointer to the kept value that
nothing reads. EA's own form is still open. The plain form differs in the last block of the first branch. Both branches store to
`gKeptTeamHappiness` through one `stfs` after they meet. The target makes the high half of its address
between the two stores of the conversion to float (0x80551390) and jumps to the `stfs` itself. The
plain form makes it in the other branch only, and jumps to that `lis`.
The percentages are from trial.py, except the first row's objdiff figure. The rows that
are not about the pointer were measured without it.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The sum in an `int`, then stored; 13.0f stored in the other branch | 97.3% objdiff; 95.3%, 117 instructions of 116. |
| The sum put straight into the global | 86.7%, 117 instructions. |
| The sum added up in a `float` | 76.7%, 129 instructions. |
| A `float` local set in both branches and stored after them | 91.4%, 116 instructions. |
| An `int` local set in both branches, 13 in the second | 84.7%, 113 instructions. |
| 13.0f stored before the test, or its branch first | 87.9%, 116 instructions, and 86.7%, 117. |
| 13.0f from a `const float` local | 79.7%, 120 instructions. |
| 13.0f from a `static const float` of the function, of the file, or a global | 95.3%, 117 instructions, as with the number itself. |
| The team stored in each branch, after the happiness or before it | 80.2% and 82.8%, 116 instructions. |
| A return in the first branch | 91.1%, 119 instructions. |
| An inline setter that takes an `int` or a `float`, or a `float` and the team | 92.4%, 122 instructions; 86.1%, 121; 72.0%, 120. |
| A pointer to the global for both stores | 77.3%, 117 instructions. |
| A `float*` or a reference that nothing reads, declared behind the first test (used, `// FAKEMATCH:`) | Identical. In front of the first test, or as the first line of the function: 95.3%, 117 instructions. The sum put straight into the global beside it: 78.8%, 115. |
| The same pointer used for the store of the 13 | Identical. Used for the sum, or for both stores: 77.3%, 117 instructions. |
| A `float* const` for one of the stores or for both, declared behind the first test | Identical. Declared at the top 95.3%, 117 instructions; without `const`, or as a reference, for both stores and the return 76.7%, 116. |
| The three kept variables in a struct | 77.6%, 116 instructions. |
| An inline setter that takes a pointer to the float and a float | 86.1%, 121 instructions, for both stores; 86.8%, 119, for one. |

The 13 is a static of the function in the form used: the constant stands in front of the double of the
conversion (0x805FF3A0), which the number itself does not give.
