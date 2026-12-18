#include "platform/process_hardening.h"

#include <windows.h>

#include <aclapi.h>
#include <sddl.h>

namespace screenlingo::platform {

namespace {

// Ends the process before Windows Error Reporting can write a crash dump.
LONG WINAPI terminateWithoutDump(EXCEPTION_POINTERS* exception) {
    TerminateProcess(GetCurrentProcess(), exception->ExceptionRecord->ExceptionCode);
    return EXCEPTION_EXECUTE_HANDLER;
}

// Other processes may only see that ScreenLingo runs, wait for it and end it.
// Reading or writing its memory, which holds captured pixels and text, needs
// a debug privilege that only administrators hold.
// 0x00101001 = SYNCHRONIZE | PROCESS_QUERY_LIMITED_INFORMATION | PROCESS_TERMINATE
constexpr const wchar_t* RESTRICTED_PROCESS_ACCESS = L"D:P(A;;0x00101001;;;OW)(A;;0x00101001;;;SY)";

}  // namespace

void disableCoreDumps() {
    SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
    SetUnhandledExceptionFilter(terminateWithoutDump);
}

void protectProcessMemory() {
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    if (ConvertStringSecurityDescriptorToSecurityDescriptorW(
            RESTRICTED_PROCESS_ACCESS, SDDL_REVISION_1, &descriptor, nullptr) == FALSE) {
        return;
    }
    PACL accessList = nullptr;
    BOOL present = FALSE;
    BOOL defaulted = FALSE;
    if (GetSecurityDescriptorDacl(descriptor, &present, &accessList, &defaulted) != FALSE &&
        present != FALSE) {
        SetSecurityInfo(GetCurrentProcess(), SE_KERNEL_OBJECT,
                        DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION, nullptr,
                        nullptr, accessList, nullptr);
    }
    LocalFree(descriptor);
}

}  // namespace screenlingo::platform
