# DrawTexture

GV4E69-rev0, `src/unk/rendermanager.cpp`, 0x803155B4. ProDG 3.9.3 with the unit's flags. 99.94% (objdiff), 128 of 128 instructions.

The colour is copied to the stack twice for `cRenderClientPool::AddTexture`, once for the overload with
five arguments and once for the real function. Only the registers of the second copy differ. The same
difference is in `DrawSavedPicture`.

None of these made it exact:

- The five-argument overload with its parameters in other orders, a return type, or `bool` and `unsigned int` for the last two.
- Calling the real function with all seven arguments.
- Two overloads, one inside the other.
- The real function taking the colour by const reference, with a copy made by the overload.
- A colour copied to a local before the call; a copy constructor in `cFloatColor`.
- The client pool in a local pointer.
