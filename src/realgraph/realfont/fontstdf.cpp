#include "font.h"

// The font file that is built into the font library. The build takes its bytes from the original.
char FONTstandfile[] __attribute__((aligned(32))) = {
#include "realgraph/realfont/fontstdf.inc"
};
