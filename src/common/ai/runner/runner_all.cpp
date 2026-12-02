// runner_all.cpp: the baserunning code as EA built it, one translation unit that includes each of
// the runner folder's source files in turn. The name is ours: EA's name for it is not in the
// binary. EA's files are known from the __FILE__ paths their code passes (runnerai, runattrib,
// runneraiprivate) and, for runnerinput and runassignment, from .rodata position alone; they follow
// here in the order of those paths (docs/filemap.md "The gameplay objects"). Files not yet written
// in C++ are left out, so the unit stays unlinked until every file is here.
// Extent: .text from 0x80256F9C, after player's static destructor (0x80256F70), to 0x8026C65C,
// the end of this object's own static initializer.
#include "common/ai/runner/runnerai.cpp"
#include "common/ai/runner/runattrib.cpp"
#include "common/ai/runner/runneraiprivate.cpp"
