# ChangePostProcConfiguration

Retail GV4E69-rev0, 0x80396114. The trials used the configured VP6 ProDG 3.9.3 `-O2` profile and the retail split object.

The configuration assignment emits the same two 24-byte aggregate-copy iterations and trailing words. The retained geometry calculations emit a total of 63 instructions against retail's 62, with 36.8% normalized similarity. The remaining differences are the register assignments and order of the geometry stores that follow the aggregate copy. The objdiff report scores the retained body at 87.58064%.
