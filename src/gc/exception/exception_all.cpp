#include "realcore/realfile/syncfile.h"
#include <string.h>

extern HANDLE_def* lbl_8068B6FC;
extern int lbl_8068B700;
extern int lbl_8068B704;

// Starts a synchronous diagnostic log at the beginning of the named file.
void OpenDiagnosticLog(const char* filename)
{
    lbl_8068B700 = 1;
    lbl_8068B704 = 0;
    if (!FILESYS_opensync(filename, 6, 100, &lbl_8068B6FC)) {
        lbl_8068B700 = 0;
    }
}

// Appends text to the log or disables writes when called with a null string.
void WriteDiagnosticLog(const char* text)
{
    if (lbl_8068B700 != 0) {
        if (text == 0) {
            lbl_8068B700 = 0;
        } else {
            HANDLE_def* file = lbl_8068B6FC;
            int offset = lbl_8068B704;
            int length = strlen(text);
            lbl_8068B704 += FILESYS_writesync(file, offset, const_cast<char*>(text), length, 100);
        }
    }
}

// Closes the active log and clears its write gate on a failed close.
void CloseDiagnosticLog()
{
    if (lbl_8068B700 != 0) {
        if (!FILESYS_closesync(lbl_8068B6FC, 100)) {
            lbl_8068B700 = 0;
        }
    }
}
