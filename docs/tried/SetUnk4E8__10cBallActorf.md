# cBallActor::SetUnk4E8 (0x80188F44)

The natural frame-count conversion plus offset measures **98.68% in the combined objdiff**
under the ai_all compiler profile. The 19 instructions perform the same conversion and
multiply-add as the target. The conversion spill, reciprocal load and incoming float
reload are scheduled in a different order.

- Reversing the sum and naming the scene pointer or the frame count each gave the same
  19-instruction difference in a trial object.
- Naming a const frame duration made a 20-instruction body with an extra float home.
- Assigning the offset to the member and then adding scene time made a 21-instruction body
  with an extra member store and load. The combined assignment remains the natural form.
