// The FIFA 2005 and UEFA maps place fixedmult here, corroborated by the full-body alignment.
// The source file of the next function remains unresolved.
#include "realcore/realmath.h"

// Multiplies signed 16.16 values, rounding ties toward positive infinity.
int fixedmult(int a, int b) {
    return ((long long)a * b + 0x8000) >> 16;
}
