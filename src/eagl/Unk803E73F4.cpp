#include "eagl/printmessage.h"

extern int lbl_8062C674;

namespace EAGL {

// Sets the highest diagnostic verbosity PrintMessage will emit.
void SetPrintMessageVerbosity(int verbosity) {
    lbl_8062C674 = verbosity;
}

} // namespace EAGL
