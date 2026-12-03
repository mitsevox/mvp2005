# AdvancePose

Target GV4E69-rev0, 0x80197A6C–0x80197B88. Advances a copy of the moving
bat pose before contact sampling. The three scaled velocity components
advance position. The angular velocity advances the angle, which wraps
to the signed half-turn range with the same floor expression as
AngleBetween in the animation chooser.

The retained source measures 69.26761% in the ai_all object report.

- Explicit displacement components built 62 instructions against 71 in
  the private comparison, at 25.56% instruction similarity. The target
  preserves a separate time copy and copies a full displacement temporary.
- An inline vector-scaling helper reproduced the 71-instruction count, at
  56.34% with the angle update first and 53.52% with the vector calculation
  first. These variants still differ in scheduling and stack traffic.
