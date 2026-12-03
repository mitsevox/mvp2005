# Csis::System::Subscribe

Retail GV4E69-rev0, 0x803B9E34. The configured CSIS ProDG 3.9.3 profile emits 105 instructions for the direct typed loops against the target's 98, at 59.1% normalized instruction similarity and 90.35714% objdiff. The compiler saves r31 and uses an extra register move around each generation increment. Both implementations derive the same table starts, relocate the three sets of names, issue a fresh key per entry, and prepend the interface's embedded link.

- Moving the increment into its own statement while keeping the high-bit mask still gives 105 instructions and 59.1% normalized similarity.
- Testing the separately incremented halfword as a signed short or comparing it against `0x8000` both give 98 instructions and 96.9% normalized similarity. The retained unsigned range test scores 99.69388% in objdiff. Its only instruction differences are the operand order of the three name-relocation adds.
- Reversing the operands in the source pointer addition, spelling it as a subscript address, and using a signed offset each still give 98 instructions and 96.9% normalized similarity. Testing the sequence for `0x7FFF` before incrementing scores 39.6% with 104 instructions and would change recovery from out-of-range values.
