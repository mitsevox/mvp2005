// ddtrap.cpp: the crash handler. On a crash, or a failed release assert, it prints a report on
// the TV, to the debug output and to crash.txt: the registers, the code around the fault, the call
// stack with function names looked up in the link map on the disc, free memory and the time since
// start-up.
// Name: EA's path string "C:/mvp2004/source/gc/exception/ddtrap.cpp" (0x805C5E08), which the halt
// at the end of HandleException passes with its line number. That __LINE__ value is EA's, set with
// #line. Built inside exception_all.cpp.
#include "eagl/device.h"
#include "gamelib/gamelib.h"
#include "gc/exception/builddate.h"
#include "gc/exception/debugswitch.h"
#include "gc/exception/exceptionreport.h"
#include "gc/exception/mapfile.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realsystem/inittmr.h"
#include "unk/platformruntime.h"
#include "unk/videoframebuffer.h"
#include <stdio.h>
#include <string.h>

char gUnknownExceptionName[] = "Unknown exception";

// The names of the console's kinds of exception, in the order of its OS_ERROR numbers, with EA's
// spelling.
const char* gExceptionNames[17] = {
    "OS_ERROR_SYSTEM_RESET",
    "OS_ERROR_MACHINE_CHECK",
    "OS_ERROR_DSI",
    "OS_ERROR_ISI",
    "OS_ERROR_EXTERNAL_INTERRUPT",
    "OS_ERROR_ALIGNMENT",
    "OS_ERROR_PROGRAM",
    "OS_ERROR_FLOATING_POINT",
    "OS_ERROR_DECREMENTER",
    "OS_ERROR_SYSTEM_CALL",
    "OS_ERROR_TRACE",
    "OS_ERROR_PERFORMACE_MONITOR",
    "OS_ERROR_BREAKPOINT",
    "OS_ERROR_SYSTEM_INTERRUPT",
    "OS_ERROR_THERMAL_INTERRUPT",
    "OS_ERROR_PROTECTION",
    "OS_ERROR_FPE"
};

cExceptionHandler* gExceptionHandler = 0;

// The crash report's file, whether it can be written to, and how much is in it.
HANDLE_def* gDiagnosticLog;
int gIsDiagnosticLogOpen;
int gDiagnosticLogSize;

void OpenDiagnosticLog(const char* filename);
void WriteDiagnosticLog(const char* text);
void CloseDiagnosticLog();
void ExceptionCallback(OSError error, OSContext* context, unsigned int dsisr, unsigned int dar);

// Clears the report, points the diagnostic screen at the picture being shown, and takes over the
// error handler of each kind of processor exception.
cExceptionHandler::cExceptionHandler()
{
    mMapFile = 0;
    if (gDebugEnabled) {
        mAssertMessage[0] = 0;
        mResourceName[0] = 0;
        mFirstTextureName[0] = 0;
        mSecondTextureName[0] = 0;
        mMapFile = new ((cMemHeap*)0) cMapFile;
        ClearRecords();

        void* frameBuffer = 0;
        GXRenderModeObj* renderMode = 0;
        EAGL::Device::Get()->GetCurrentRenderContext()->EXTENSION_OBJ.GetXFBInformation(frameBuffer, renderMode);
        InstallActiveVideoFrameBuffer(frameBuffer, renderMode);

        OSErrorHandler handler = (OSErrorHandler)ExceptionCallback;
        OSErrorHandler previous[17];
        previous[6] = OSSetErrorHandler(6, handler);
        previous[10] = OSSetErrorHandler(10, handler);
        previous[12] = OSSetErrorHandler(12, handler);
        previous[0] = OSSetErrorHandler(0, handler);
        previous[1] = OSSetErrorHandler(1, handler);
        previous[2] = OSSetErrorHandler(2, handler);
        previous[3] = OSSetErrorHandler(3, handler);
        previous[5] = OSSetErrorHandler(5, handler);
        previous[11] = OSSetErrorHandler(11, handler);
        previous[13] = OSSetErrorHandler(13, handler);
        previous[14] = OSSetErrorHandler(14, handler);
        previous[15] = OSSetErrorHandler(15, handler);
    }
}

// Creates the crash handler the first time it is needed.
cExceptionHandler* cExceptionHandler::Get()
{
    if (!gExceptionHandler)
        gExceptionHandler = new ((cMemHeap*)0) cExceptionHandler;
    return gExceptionHandler;
}

// An assert that stays in the release build: keeps the message for the report, then crashes on
// purpose with a write to address 0 so the handler takes over.
void cExceptionHandler::RelAssert(bool condition, const char* message)
{
    if (gDebugEnabled && !condition) {
        strncpy(mAssertMessage, message, sizeof(mAssertMessage));
        mAssertMessage[sizeof(mAssertMessage) - 1] = 0;
        *(int*)0 = 0;
    }
}

// Clears the recorded resource name or copies a supplied name into the fixed field.
void cExceptionHandler::SetResourceName(const char* name)
{
    mResourceName[0] = 0;
    if (name != 0) {
        strncpy(mResourceName, name, sizeof(mResourceName));
    }
}

// Updates the diagnostic name for the first texture binding.
void cExceptionHandler::SetFirstTextureName(const char* name)
{
    mFirstTextureName[0] = 0;
    if (name != 0) {
        strncpy(mFirstTextureName, name, sizeof(mFirstTextureName));
    }
}

// Updates the diagnostic name for the second texture binding.
void cExceptionHandler::SetSecondTextureName(const char* name)
{
    mSecondTextureName[0] = 0;
    if (name != 0) {
        strncpy(mSecondTextureName, name, sizeof(mSecondTextureName));
    }
}

// Tests an address against the low-bit mask for a power-of-two alignment.
bool cExceptionHandler::IsAligned(const void* address, unsigned int alignment)
{
    return (reinterpret_cast<unsigned long>(address) & (alignment - 1)) == 0;
}

// Prints the 32 general registers in two columns, then the link, condition, fault address and data
// fault registers.
void cExceptionHandler::ReportRegisters(OSContext* context, unsigned int dsisr, unsigned int dar)
{
    OSReport("Registers\n");
    for (int i = 0; i < 16; ++i) {
        OSReport("r%-2d  = 0x%08x (%14d)  r%-2d  = 0x%08x (%14d)\n", i, context->gpr[i], context->gpr[i],
                 i + 16, context->gpr[i + 16], context->gpr[i + 16]);
    }
    OSReport("LR   = 0x%08x                   CR   = 0x%08x\n", context->lr, context->cr);
    OSReport("SRR0 = 0x%08x                   SRR1 = 0x%08x\n", context->srr0, context->srr1);
    OSReport("DSISR= 0x%08x                   DAR  = 0x%08x\n", dsisr, dar);
    OSReport("\n");
}

// Prints the seven instruction words from four before the fault, with an arrow in place of the
// address of the one that faulted.
void cExceptionHandler::ReportCode(unsigned int* address)
{
    PrintActiveVideoFrameBuffer(1, 2, "Disassembly:");
    OSReport("\nDisassembly:\n");
    WriteDiagnosticLog("\nDisassembly:\n");
    unsigned int* code = address - 4;
    for (int row = 13; row < 20; ++row) {
        char text[16] = "";
        if (code == address) {
            OSReport("      -->");
            PrintActiveVideoFrameBuffer(3, row - 10, "      -->");
            WriteDiagnosticLog("-->");
        } else {
            OSReport("%08x:", code);
            sprintf(text, "%08x:", code);
            PrintActiveVideoFrameBuffer(3, row - 10, text);
            WriteDiagnosticLog(text);
        }
        if (IsAligned(code, 4)) {
            OSReport("%08x:\n", *code);
            sprintf(text, "%08x:", *code);
            PrintActiveVideoFrameBuffer(12, row - 10, text);
            WriteDiagnosticLog(text);
        }
        WriteDiagnosticLog("\n");
        ++code;
    }
}

// Follows the chain of stack frames, up to 32 deep, and keeps each return address so its function
// can be looked up. The fault address is not used.
void cExceptionHandler::ReportCallStack(unsigned int* address, unsigned int* frame)
{
    OSReport("\nAddress:      Back Chain    LR Save\n");
    unsigned int i;
    unsigned int* p;
    for (i = 0, p = frame; p && p != (unsigned int*)-1 && i++ < 32; p = (unsigned int*)*p) {
        if (p[1]) {
            char caller[16] = "";
            OSReport("  0x%08x:   0x%08x    0x%08x\n", p, p[0], p[1]);
            sprintf(caller, "%08x", p[1]);
            RememberAddress(caller);
        } else {
            OSReport("--------");
        }
    }
    ReportCallStackNames();
}

// The console calls this on any of the exceptions the handler took over.
void ExceptionCallback(OSError error, OSContext* context, unsigned int dsisr, unsigned int dar)
{
    cExceptionHandler* handler = cExceptionHandler::Get();
    if (handler)
        handler->HandleException(error, context, dsisr, dar);
}

// Clears the screen, prints the whole crash report and halts the console.
void cExceptionHandler::HandleException(OSError error, OSContext* context, unsigned int dsisr, unsigned int dar)
{
    OSContext exceptionContext;
    OSClearContext(&exceptionContext);
    OSSetCurrentContext(&exceptionContext);
    OSEnableInterrupts();
    OpenDiagnosticLog("crash.txt");
    VISetBlack(0);
    VIFlush();
    VISetBlack(0);
    VIFlush();
    VISetBlack(0);
    VIFlush();
    SetActiveVideoFrameBufferLogMirroring(0);
    FillActiveVideoFrameBufferColor(&gTextScreenBlue);
    SetActiveVideoFrameBufferTextColor(&gTextScreenWhite);
    if (mAssertMessage[0] == 0) {
        char text[80] = "";
        PrintActiveVideoFrameBuffer(1, 1, "Exception:");
        OSReport("\n");
        OSReport("Exception: ");
        if (error < 17) {
            PrintActiveVideoFrameBuffer(12, 1, gExceptionNames[error]);
            OSReport("%s\n", gExceptionNames[error]);
            sprintf(text, "%s\n", gExceptionNames[error]);
            WriteDiagnosticLog(text);
        } else {
            PrintActiveVideoFrameBuffer(12, 1, gUnknownExceptionName);
            OSReport("%s\n", gUnknownExceptionName);
            sprintf(text, "%s\n", gUnknownExceptionName);
            WriteDiagnosticLog(text);
        }
        OSReport("\n");
    } else {
        PrintActiveVideoFrameBuffer(1, 1, "RelAssert:");
        OSReport("\n");
        OSReport("RelAssert: ");
        PrintActiveVideoFrameBuffer(12, 1, mAssertMessage);
        OSReport("%s\n", mAssertMessage);
        char text[80] = "";
        sprintf(text, "%s\n", mAssertMessage);
        WriteDiagnosticLog(text);
        OSReport("\n");
    }
    ReportRegisters(context, dsisr, dar);
    unsigned int* address = (unsigned int*)context->srr0;
    if (((unsigned int)address & 3) == 0)
        ReportCode(address);
    ReportCallStack(address, (unsigned int*)context->gpr[1]);
    ReportSystem();
    SetActiveVideoFrameBufferLogMirroring(0);
    PresentActiveVideoFrameBuffer();
    CloseDiagnosticLog();
    OSSetCurrentContext(context);
    OSClearContext(&exceptionContext);
#line 760 "C:/mvp2004/source/gc/exception/ddtrap.cpp"
    OSPanic(__FILE__, __LINE__, "cExceptionHandler calling OSHalt()\n");
}

// Starts a synchronous diagnostic log at the beginning of the named file.
void OpenDiagnosticLog(const char* filename)
{
    gIsDiagnosticLogOpen = 1;
    gDiagnosticLogSize = 0;
    if (!FILESYS_opensync(filename, 6, 100, &gDiagnosticLog)) {
        gIsDiagnosticLogOpen = 0;
    }
}

// Appends text to the log or disables writes when called with a null string.
void WriteDiagnosticLog(const char* text)
{
    if (gIsDiagnosticLogOpen != 0) {
        if (text == 0) {
            gIsDiagnosticLogOpen = 0;
        } else {
            HANDLE_def* file = gDiagnosticLog;
            int offset = gDiagnosticLogSize;
            int length = strlen(text);
            gDiagnosticLogSize += FILESYS_writesync(file, offset, const_cast<char*>(text), length, 100);
        }
    }
}

// Closes the active log and clears its write gate on a failed close.
void CloseDiagnosticLog()
{
    if (gIsDiagnosticLogOpen != 0) {
        if (!FILESYS_closesync(gDiagnosticLog, 100)) {
            gIsDiagnosticLogOpen = 0;
        }
    }
}

// Marks the address and text fields empty in each diagnostic record.
void cExceptionHandler::ClearRecords()
{
    for (int index = 0; index < 8; ++index) {
        mRecords[index].mText[0] = 0;
        mRecords[index].mAddress[0] = 0;
        mRecords[index].mHasText = 0;
    }
}

// Saves a return address in the first empty record, skipping the sentinel.
void cExceptionHandler::RememberAddress(const char* address)
{
    if (strcmp(address, "80003250") == 0) {
        return;
    }
    for (int index = 0; index < 8; ++index) {
        if (mRecords[index].mAddress[0] == 0) {
            strncpy(mRecords[index].mAddress, address, sizeof(mRecords[index].mAddress));
            mRecords[index].mAddress[8] = 0;
            break;
        }
    }
}

// Converts a digit from a lowercase hexadecimal address.
int cExceptionHandler::DecodeHexDigit(char digit)
{
    int value = digit - '0';
    int result = digit - 'a' + 10;
    if ((unsigned char)value <= 9) {
        result = value;
    }
    return result;
}

// Adds a pair of hexadecimal digits and updates the carry for the next column.
char cExceptionHandler::AddHexDigit(char lhs, char rhs, int* carry)
{
    int sum = DecodeHexDigit(lhs) + DecodeHexDigit(rhs) + *carry;
    *carry = sum / 16;
    sum -= *carry * 16;
    char encoded;
    if (sum <= 9) {
        encoded = sum + '0';
    } else {
        encoded = sum + 'a' - 10;
    }
    return encoded;
}

// Adds two eight-digit addresses and terminates the eight-digit result.
void cExceptionHandler::AddHexAddresses(const char* lhs, const char* rhs, char* sum)
{
    int carry = 0;
    for (int index = 7; index >= 0; --index) {
        sum[index] = AddHexDigit(lhs[index], rhs[index], &carry);
    }
    sum[8] = 0;
}

// Checks for more than 24 leading spaces within the first 256 bytes of a diagnostic line.
bool cExceptionHandler::HasLongIndent(const char* line)
{
    int count = 0;
    for (int index = 0; index < 256; ++index) {
        if (line[index] != ' ') {
            break;
        }
        ++count;
    }
    return count > 24;
}

// Returns the first unresolved address strictly between the endpoints.
int cExceptionHandler::FindAddressInRange(const char* first, const char* last)
{
    bool found = false;
    for (int index = 0; index < 8; ++index) {
        if (mRecords[index].mHasText == 0 && mRecords[index].mAddress[0] != 0) {
            int lower = strcmp(first, mRecords[index].mAddress);
            found = true;
            if (lower < 0 && strcmp(last, mRecords[index].mAddress) > 0) {
                return index;
            }
        }
    }
    return found ? -1 : -2;
}

// Reads the link map on the disc from start to end to find the function behind each return
// address, then prints the call stack by name.
void cExceptionHandler::ReportCallStackNames()
{
    mMapFile->Reopen();
    bool atEnd;
    do {
        char address[9] = "";
        char size[9] = "";
        char name[0x401] = "";
        char last[9] = "";
        atEnd = !mMapFile->GetLine(address, size, name);
        if (HasLongIndent(name)) {
            AddHexAddresses(address, size, last);
            int index = FindAddressInRange(address, last);
            if (index >= 0) {
                strncpy(mRecords[index].mText, name, sizeof(mRecords[index].mText));
                mRecords[index].mHasText = 1;
            } else if (index == -2) {
                break;
            }
        }
    } while (!atEnd);

    OSReport("\nCall Stack:\n");
    PrintActiveVideoFrameBuffer(1, 10, "Call Stack:");
    WriteDiagnosticLog("\nCallStack:\n");
    for (int i = 0; i < 8; ++i) {
        if (mRecords[i].mHasText) {
            char text[256] = "";
            sprintf(text, "%s:%s", mRecords[i].mAddress, &mRecords[i].mText[25]);
            OSReport("%s\n", text);
            WriteDiagnosticLog(text);
            text[38] = 0;
            PrintActiveVideoFrameBuffer(2, i + 11, text);
        }
    }
}

// Prints when the game was built, the free memory in its three heaps and how long it has been
// running. The build stamp is the retail build's date and time.
void cExceptionHandler::ReportSystem()
{
    char text[64] = "";
    unsigned int defaultFree = GetDefaultHeapFreeKiB();
    unsigned int defaultLargest = GetDefaultHeapLargestFreeBlockKiB();
    unsigned int mainFree = GetMainHeapFreeKiB();
    unsigned int mainLargest = GetMainHeapLargestFreeBlockKiB();
    unsigned int frontendFree = GetFrontendHeapFreeKiB();
    unsigned int frontendLargest = GetFrontendHeapLargestFreeBlockKiB();
    int ticks = TIMER_getticks();
    unsigned int time = ticks / TIMER_getfrequency();
    unsigned int hours = time / 3600.0f;
    unsigned int minutes = (time - hours * 3600) / 60.0f;
    unsigned int seconds = time - hours * 3600;
    seconds -= minutes * 60;

    sprintf(text, "Build: %s, %s", BUILD_DATE, BUILD_TIME);
    OSReport("\n%s\n", text);
    PrintActiveVideoFrameBuffer(1, 20, text);
    WriteDiagnosticLog(text);
    sprintf(text, "Mem:     %d   %d", defaultFree, defaultLargest);
    OSReport("%s\n", text);
    PrintActiveVideoFrameBuffer(1, 21, text);
    WriteDiagnosticLog(text);
    sprintf(text, "Bst:     %d   %d", mainFree, mainLargest);
    OSReport("%s\n", text);
    PrintActiveVideoFrameBuffer(1, 22, text);
    WriteDiagnosticLog(text);
    sprintf(text, "FE:      %d   %d", frontendFree, frontendLargest);
    OSReport("%s\n", text);
    PrintActiveVideoFrameBuffer(1, 23, text);
    WriteDiagnosticLog(text);
    sprintf(text, "Up Time: %d:%02d:%02d", hours, minutes, seconds);
    OSReport("%s\n", text);
    PrintActiveVideoFrameBuffer(1, 24, text);
    WriteDiagnosticLog(text);
    OSReport("\n");
}
