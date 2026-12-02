# SNDSTRMI_framescallback

GV4E69-rev0, `sst.c`, entry `0x803A9D98`. The linked build uses the original object.

- A `do` loop transfers the leftover count and repeats while it is nonzero. It scores 91.07% in objdiff. The compiler compares the transferred value after moving it, which changes the tail branch.
- A `for` loop with an explicit break before the transfer scored 85.48% in objdiff. The compiler brings the post-test branches closer to retail but adds scheduling differences in the setup and tail.
