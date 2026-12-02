# CreatePostProcInstance

Retail GV4E69-rev0, 0x8039620C. Trials used the pinned VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

A direct allocation and early null return generated 28 instructions to the retail 26 (85.19% normalized similarity with the assembly callee label). The compiler added a CR1 clear for memset and moved the null result into a separate path. The allocation, clear, configuration and default noise mode are retained.

The target objdiff report scores this reconstruction at 84.42308%.
