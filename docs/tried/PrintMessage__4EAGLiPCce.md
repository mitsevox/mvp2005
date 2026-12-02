# EAGL::PrintMessage (GV4E69-rev0)

- The `va_start` inside the verbosity guard reproduces the target's varargs save area, callback frame and stdout fallback under the existing `-O2 -G0`. The trial has 54 instructions versus 53 and scores 96.79245% in objdiff.
- The compiled fallback loads `_impure_ptr` through a `lis` and a separate `lwz`. Retail uses one SDA load at 0x803E73D8. The exact profile for this object remains unresolved.
