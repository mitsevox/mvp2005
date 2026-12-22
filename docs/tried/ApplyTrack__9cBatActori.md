# cBatActor::ApplyTrack (0x8019AE90)

91 instructions against 93, 89.1% alike, 77.62% in objdiff. The target keeps the address of the
actor's animation client (+0xA0) in a register and reads the scene through it twice, the second time
for the player on the roster. Ours reads the scene straight from the actor and keeps it.

- The scene asked for again at the roster: 91, 89.1%, no change.
- The scene asked for at every use, or after the choice by weight: 91, 87.0%.
- A local pointer to the client, with the scene asked for at every use: 92, 88.6%.
