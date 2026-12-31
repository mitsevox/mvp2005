/* SN ProDG libm (newlib 1.8.2): infinity as a constant, for HUGE_VAL. No code of the game reads it. */

const union { long i[2]; double d; } __infinity = {{0x7FF00000, 0x00000000}};
