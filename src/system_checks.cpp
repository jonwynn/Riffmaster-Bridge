#include "system_checks.h"
#include "mapping.h"
#include <windows.h>
#include <cfgmgr32.h>
#include <tlhelp32.h>
#include <shellapi.h>
#include <cwchar>
#include <string>
#include <tuple>
#include <vector>

namespace riff {
namespace {
constexpr auto theme_key = L"Software\\RiffmasterBridge";

bool enabled(HKEY hive, const wchar_t* key, const wchar_t* property) {
    DWORD value = 0, bytes = sizeof(value);
    return RegGetValueW(hive, key, property, RRF_RT_REG_DWORD, nullptr, &value, &bytes) ==
           ERROR_SUCCESS && value == 1;
}

void get_runtime(SystemChecks& s) {
    wchar_t root[MAX_PATH]{};
    const UINT n = GetSystemDirectoryW(root, MAX_PATH);
    if (!n || n >= MAX_PATH) return;
    const auto path = std::wstring(root) + L"\\GameInputRedist.dll";
    const DWORD bytes = GetFileVersionInfoSizeW(path.c_str(), nullptr);
    if (!bytes || bytes > 4 * 1024 * 1024) return;
    std::vector<BYTE> data(bytes);
    if (!GetFileVersionInfoW(path.c_str(), 0, bytes, data.data())) return;
    VS_FIXEDFILEINFO* info = nullptr;
    UINT len = 0;
    if (!VerQueryValueW(data.data(), L"\\", reinterpret_cast<LPVOID*>(&info), &len)
        || len < sizeof(*info) || !info) return;
    const auto major = HIWORD(info->dwFileVersionMS);
    const auto minor = LOWORD(info->dwFileVersionMS);
    const auto build = HIWORD(info->dwFileVersionLS);
    s.installed = std::to_wstring(major) + L"." + std::to_wstring(minor) + L"." + std::to_wstring(build);
    s.runtime = major > 4 || (major == 4 && (minor > 1 || (minor == 1 && build >= 327)));
}

void check_receiver(SystemChecks& s) {
    // USB parent only. The HID child also contains the same vendor and product IDs.
    constexpr auto flags = CM_GETIDLIST_FILTER_ENUMERATOR | CM_GETIDLIST_FILTER_PRESENT;
    ULONG chars = 0;
    if (CM_Get_Device_ID_List_SizeW(&chars, L"USB", flags) != CR_SUCCESS ||
        chars < 1 || chars > 1024 * 1024) return;
    std::vector<wchar_t> ids(chars + 1);
    if (CM_Get_Device_ID_ListW(L"USB", ids.data(), chars, flags) != CR_SUCCESS) return;
    s.receivers = 0;
    constexpr wchar_t prefix[] = L"USB\\VID_0E6F&PID_0248\\";
    for (auto id = ids.data(); *id; id += wcslen(id) + 1) {
        if (_wcsnicmp(id, prefix, std::size(prefix) - 1)) continue;
        ++s.receivers;
        DEVINST node{};
        if (CM_Locate_DevNodeW(&node, id, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS) continue;
        wchar_t service[256]{};
        ULONG bytes = sizeof(service);
        if (CM_Get_DevNode_Registry_PropertyW(node, CM_DRP_SERVICE, nullptr, service, &bytes, 0) == CR_SUCCESS)
            s.wrong_driver = !_wcsicmp(service, L"WinUSB") || !_wcsicmp(service, L"libusbK") ||
                             !_wcsicmp(service, L"libusb0");
    }
}

void check_processes(SystemChecks& s) {
    const auto snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) { s.game = Mode::unknown; return; }
    PROCESSENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    if (Process32FirstW(snapshot, &entry)) do {
        if (!_wcsicmp(entry.szExeFile, L"RB4InstrumentMapper.exe") ||
            !_wcsicmp(entry.szExeFile, L"RB4InstrumentMapper.CLI.exe")) s.mapper = true;
        if (_wcsicmp(entry.szExeFile, L"Clone Hero.exe") || s.game == Mode::native_game) continue;
        s.game = Mode::unknown;
        HANDLE proc = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, entry.th32ProcessID);
        if (!proc) continue;
        wchar_t path[32768]{};
        DWORD len = DWORD(std::size(path));
        const bool known = QueryFullProcessImageNameW(proc, 0, path, &len) != FALSE;
        CloseHandle(proc);
        if (!known) continue;
        const auto slash = wcsrchr(path, L'\\');
        if (!slash || wcsncmp(path, L"\\\\", 2) == 0 || path[1] != L':' ||
            GetDriveTypeW(std::wstring(path,3).c_str()) == DRIVE_REMOTE) continue;
        *slash = 0;
        const auto dll = std::wstring(path) + L"\\Clone Hero_Data\\Plugins\\x86_64\\SLInput.dll";
        s.game = GetFileAttributesW(dll.c_str()) != INVALID_FILE_ATTRIBUTES ? Mode::native_game : Mode::legacy;
    } while (Process32NextW(snapshot, &entry));
    CloseHandle(snapshot);
}

bool driver_installed() {
    HKEY key{};
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Services\\ViGEmBus",
                      0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) return false;
    RegCloseKey(key);
    return true;
}
}

bool developer_mode() {
    return enabled(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\AppModelUnlock",
                   L"AllowDevelopmentWithoutDevLicense");
}
bool admin_mode() {
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    TOKEN_ELEVATION state{};
    DWORD count = 0;
    GetTokenInformation(token, TokenElevation, &state, sizeof(state), &count);
    CloseHandle(token);
    return state.TokenIsElevated != 0;
}
bool read_light_preference() { return enabled(HKEY_CURRENT_USER, theme_key, L"Light"); }
bool save_light_preference(bool light) {
    DWORD value = light ? 1u : 0u;
    return RegSetKeyValueW(HKEY_CURRENT_USER, theme_key, L"Light", REG_DWORD, &value, sizeof(value)) == ERROR_SUCCESS;
}
bool request_admin(unsigned& error) {
    wchar_t self[32768]{}, sys[MAX_PATH]{};
    DWORD count = GetModuleFileNameW(nullptr, self, DWORD(std::size(self)));
    const auto syslen = GetSystemDirectoryW(sys, MAX_PATH);
    if (!count || count >= std::size(self) || !syslen || syslen >= MAX_PATH) {
        error = ERROR_BAD_PATHNAME; return false;
    }
    SHELLEXECUTEINFOW action{};
    action.cbSize = sizeof(action);
    action.fMask = SEE_MASK_NOASYNC | SEE_MASK_FLAG_NO_UI;
    action.lpVerb = L"runas";
    action.lpFile = self;
    action.lpParameters = L"--connect";
    action.lpDirectory = sys;
    action.nShow = SW_SHOWNORMAL;
    if (ShellExecuteExW(&action)) return true;
    error = GetLastError();
    return false;
}

Gate SystemChecks::gate() const noexcept {
    if (game == Mode::native_game) return Gate::native_game;
    if (mapper) return Gate::mapper;
    if (receivers > 1) return Gate::multiple;
    if (wrong_driver) return Gate::receiver;
    if (!runtime) return Gate::runtime;
    if (!developer) return Gate::developer;
    if (!driver) return Gate::bus;
    return Gate::ok;
}
bool SystemChecks::operator==(const SystemChecks& b) const {
    return std::tie(game,mapper,admin,developer,driver,runtime,wrong_driver,receivers,installed) ==
           std::tie(b.game,b.mapper,b.admin,b.developer,b.driver,b.runtime,b.wrong_driver,b.receivers,b.installed);
}
SystemChecks inspect() {
    SystemChecks info;
    info.admin = admin_mode();
    info.developer = developer_mode();
    info.driver = driver_installed();
    get_runtime(info);
    check_receiver(info);
    check_processes(info);
    return info;
}
}
