#pragma once

// Opt-in native assertion trace for unattended Windows Qt regression runs.
#if defined(_WIN32) && defined(_DEBUG)
#include <windows.h>
#include <dbghelp.h>
#include <crtdbg.h>
#include <cstdio>
#pragma comment(lib, "dbghelp.lib")
inline int qtCrtTrace(int, char* message, int*) {
    std::fprintf(stderr, "CRT assertion: %s\n", message);
    void* frames[48]{};
    const auto count = CaptureStackBackTrace(0, 48, frames, nullptr);
    const auto process = GetCurrentProcess();
    SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME);
    SymInitialize(process, nullptr, TRUE);
    alignas(SYMBOL_INFO) char buffer[sizeof(SYMBOL_INFO) + MAX_SYM_NAME]{};
    auto* symbol = reinterpret_cast<SYMBOL_INFO*>(buffer);
    symbol->SizeOfStruct = sizeof(SYMBOL_INFO); symbol->MaxNameLen = MAX_SYM_NAME;
    for (unsigned i = 0; i < count; ++i) {
        const auto address = reinterpret_cast<DWORD64>(frames[i]);
        DWORD64 displacement = 0; DWORD lineDisplacement = 0;
        IMAGEHLP_LINE64 line{}; line.SizeOfStruct = sizeof(line);
        if (SymFromAddr(process, address, &displacement, symbol))
            std::fprintf(stderr, "%u: %s + %llu", i, symbol->Name, displacement);
        else std::fprintf(stderr, "%u: %p", i, frames[i]);
        if (SymGetLineFromAddr64(process, address, &lineDisplacement, &line))
            std::fprintf(stderr, " (%s:%lu)", line.FileName, line.LineNumber);
        std::fputc('\n', stderr);
    }
    std::fflush(stderr);
    return FALSE;
}
inline void installQtCrtTrace() {
    if (GetEnvironmentVariableA("LTC_TEST_STACKTRACE", nullptr, 0))
        _CrtSetReportHook(qtCrtTrace);
}
#else
inline void installQtCrtTrace() {}
#endif
