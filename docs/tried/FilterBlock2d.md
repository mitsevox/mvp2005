# FilterBlock2d

Retail GV4E69-rev0 at `0x80397F98`, measured with the unchanged VP6 ProDG profile.

- The first pass writes eleven rows of eight words to `0x8069C340`. The second pass starts at row one and uses the preceding row for its first tap.
- Passing the single workspace plus eight samples gives `0x8069C340 + 0x20`. Retail refers directly to the interior label at the same address, `0x8069C360`. The direct object diff scores 99.655174%. The standard progress report scores 100%, and literal validation passes with the same effective address.
- The discarded standalone interior declaration reproduces the relocation while placing the first vertical tap outside the declared array. The source uses the shared workspace and keeps both existing labels and extents.
