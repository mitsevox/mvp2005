# cTimeWarp constructor (0x802A477C)

Under `animation_all.cpp`'s pinned `-Os -G0 -ffloat-store -ffast-math` profile,
the kept source initializes the `cAnimationWarp` base and copies the default
Start and End event IDs into the two tuning members. Both bodies are 0x5C bytes.
At 0x802A47AC retail forms the vtable high address before the second event-ID
load. The compiled body places the same high address one instruction later.

| Tested source form | objdiff |
| --- | ---: |
| Assign Start then End in the body | 91.304344% |
| Initialize both members in the initializer list | 91.304344% |
| Assign End then Start in the body | 91.21739% |
| Initialize Start in the initializer list, then assign End in the body | 91.304344% |
| Read both defaults into named locals, then assign them to the members | 91.304344% |
