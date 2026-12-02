# SHAPE_getpixeladr (GV4E69-rev0)

- The byte-address wrapper and first shared offset calculation with a counted for loop scored 84.33708% in objdiff. The referenced-data lookup already uses the target's relative offset branch.
- The guarded mip loop in the offset helper raises this to 93.32584% in objdiff. GCC still uses different saved registers for the pixel coordinates and computes the return address from a different allocation of the result.
