#include <worker/WorkerCommands.h>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <string>
#include <vector>

static std::string wideToUtf8(const wchar_t *ws) {
    if (!ws || !*ws) return {};
    const int len = WideCharToMultiByte(CP_UTF8, 0, ws, -1, nullptr, 0, nullptr, nullptr);
    if (len <= 1) return {};
    std::string out(static_cast<std::size_t>(len - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, ws, -1, out.data(), len, nullptr, nullptr);
    return out;
}

int wmain(int argc, wchar_t *argv[]) {
    std::vector<std::string> storage;
    storage.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        storage.push_back(wideToUtf8(argv[i]));
    }
    std::vector<char *> utf8Argv;
    utf8Argv.reserve(storage.size());
    for (auto &s : storage) {
        utf8Argv.push_back(s.data());
    }
    return ltc::worker::runCli(argc, utf8Argv.data());
}
#else
int main(int argc, char *argv[]) {
    return ltc::worker::runCli(argc, argv);
}
#endif
