// Explicit opt-in bench test. Receives hardware input only. No synthetic strokes.
#include "bridge.h"
#include <windows.h>
#include <cstdio>
#include <cwchar>

int wmain(int argc, wchar_t** argv) {
    SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (argc != 2 || wcscmp(argv[1], L"--hardware-test") != 0) return 2;
    WCHAR path[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, path, MAX_PATH-40)) return 3;
    WCHAR* file = wcsrchr(path, L'\\');
    if (!file) return 4;
    wcscpy_s(file + 1, 32, L"session.txt");
    HANDLE output = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (output == INVALID_HANDLE_VALUE) return 5;
    int result = 1;
    {
        riff::Bridge bridge;
        auto started = GetTickCount64();
        auto last = started;
        while (true) {
            const auto now = GetTickCount64();
            const auto s = bridge.status();
            const bool finished = bridge.finished();
            if (now - last >= 1000 || finished) {
                char line[256]{};
                int n = sprintf_s(line, "%llus phase=%u code=%08X slot=%u reports=%llu invalid=%llu frets=%02X controls=%04X up=%llu down=%llu bar=%u\r\n",
                    (now - started)/1000,unsigned(s.phase),s.error,s.slot,s.sent,s.bad,
                    unsigned(s.played),unsigned(s.seen),s.up,s.down,unsigned(s.peak_bar));
                DWORD written = 0;
                if(n > 0) WriteFile(output,line,DWORD(n),&written,nullptr);
                last = now;
            }
            if (finished) {
                result = (s.phase == riff::Phase::closed && s.sent > 0 && !s.bad) ? 0 : 1;
                break;
            }
            if (now - started >= 165000) bridge.request_stop();
            Sleep(60);
        }
    }
    CloseHandle(output);
    return result;
}
