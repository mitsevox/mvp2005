# cSceneObject::BlendRotation (0x8037DB54)

Turns an object to between two recorded rotations, either quaternions or angles.

The percentages after the first row are `trial.py`'s; the kept form has 99.1% there.

| Variant | Match | Result |
|---|---:|---|
| Each angle in one expression | 99.6% in objdiff | Kept. 319 of 319 instructions: for the last angle, z, the target loads the share after the other two loads, ours before them. |
| The product first in the sum, for z or for all three | 99.1% | The same order of loads. |
| A helper for one angle, its arguments by reference | 99.1% | The same order of loads. By value: 337 instructions, 77.7%. |
| The share first in the product, for z | 98.4% | |
| The product for z stored first and then added to | 95.5% | |
| The difference for z in a local | 91.2% | |
| The share copied to a local | 92.8% | |
| The result without its start value | 93.5% | 310 instructions. |

In round 14 (2026-12-31) about 350 more forms were tried, small fakes included: locals, references and helpers for the share, dead tests in the branches, conditional expressions. None puts the load of the share behind the other two for z. In the target GCC knows the share there as a value that is loaded once and used once, set in another block, and puts its load right in front of the multiplication. Only two dead tests and a helper together looked able to do that, which is more than a small fake.
