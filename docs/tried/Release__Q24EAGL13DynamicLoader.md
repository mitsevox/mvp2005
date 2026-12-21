# DynamicLoader::Release (0x803E97C4)

Compiled as `NonMatching`. The recovered path unlinks the object from its neighbors,
frees its two per-symbol arrays and the 0x430-byte allocation, clears the handle, and
resets the resolved flag. The source uses the same loaded object for all lifetime operations.

- A named local for the typed handle and explicit conditional frees scored 94.82% in objdiff.
  The compiler swaps the two saved registers holding the handle and `this`. It also loads
  a separate zero to clear the handle where the target reuses a saved register.
- At `-O3 -G0` (2026-12-21) the register swap is the same. Six forms leave it unchanged: the unlink
  and the frees in a static inline `dlclose` returning int, returning nothing or taking the handle
  by reference, and clearing the local object pointer after the free.
