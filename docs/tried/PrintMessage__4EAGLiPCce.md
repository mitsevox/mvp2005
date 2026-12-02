# EAGL::PrintMessage (GV4E69-rev0)

- Retail obtains stdout from `_impure_ptr` and calls `vfprintf` directly. The scratch trial used the libc-internal `src/libc/newlib_stdio.h` for those declarations. Game code needs a canonical interface under `include/libc/` before the body can be added.
- With `va_start` inside the verbosity guard, the scratch build scored 96.79245% in objdiff. Under the existing `-O2 -G0`, it uses `lis` and `lwz` for `_impure_ptr`; retail uses one SDA load at 0x803E73D8. The trial emitted 54 instructions against 53.
