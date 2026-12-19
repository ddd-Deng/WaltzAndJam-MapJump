#include "unity.hpp"
#include "language.hpp"
#include "mapjump.hpp"
#include "portable.hpp"
static ULONGLONG started;
static bool busy = false, ready = false;
static void CALLBACK timer(HWND, UINT, UINT_PTR id, DWORD) {
    if (busy)
        return;
    busy = true;
    try {
        auto now = GetTickCount64();
        if (!ready && now - started > 3800) {
            HMODULE mod = GetModuleHandleW(L"GameAssembly.dll");
            if (mod) {
                bindAPI(mod);
                if (domain_get() && thread_current()) {
                    trace("IL2CPP thread %lu", GetCurrentThreadId());
                    initJump();
                    ready = true;
                }
            }
        }
        if (ready)
            tick(now);
    } catch (const exception& e) {
        trace("error: %s", e.what());
        if (!ready)
            KillTimer(nullptr, id);
        onError();
    }
    busy = false;
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR cmd, int show) {
    const bool check = wcscmp(cmd, L"--check") == 0;
    auto fail = [check](const wchar_t* message, int code) {
        if (!check)
            MessageBoxW(nullptr, message, tr(L"MapJump · 地图传送", L"MapJump"), MB_ICONERROR);
        return code;
    };
    wchar_t path[MAX_PATH];
    DWORD n = GetModuleFileNameW(nullptr, path, MAX_PATH);
    if (!n || n >= MAX_PATH)
        return fail(tr(L"游戏安装路径过长，无法定位游戏目录。", L"The game folder path is too long."), 2);
    auto base = wcsrchr(path, L'\\');
    if (!base || _wcsicmp(base + 1, L"MapJump.exe") != 0)
        return fail(tr(L"请保留文件名 MapJump.exe。创建桌面快捷方式后，可以自由修改快捷方式的名称。",
                       L"Keep the filename MapJump.exe. You can rename a desktop shortcut instead."),
                    3);
    *base = 0;
    if (!SetCurrentDirectoryW(path))
        return fail(tr(L"无法访问游戏目录。", L"Cannot open the game folder."), 4);
    if (auto error = portable::prepare(path))
        return fail(error, 5);

    // The runtime field layouts and serialized map data were tested on this build.
    // Give the player a choice before invoking a different build.
    ifstream boot("WaltzAndJam_Data/boot.config");
    string line;
    bool tested = false;
    while (getline(boot, line)) {
        if (line == "build-guid=d0c85b8b73f74125ae1a97001d1d904a")
            tested = true;
    }
    if (!tested && !check &&
        MessageBoxW(nullptr,
                    tr(L"游戏版本与测试版本不同，传送可能失效或导致崩溃。建议先备份存档。仍要继续吗？",
                       L"This game build has not been tested. MapJump may fail or crash. Back up your save "
                       L"before continuing. Launch anyway?"),
                    L"MapJump", MB_YESNO | MB_DEFBUTTON2 | MB_ICONWARNING) != IDYES)
        return 7;
    if (check) {
        try {
            loadAtlas();
            return 0;
        } catch (const exception&) {
            return 6;
        }
    }
    logFile = _wfopen(L"MapJump.log", L"w");
    trace("MapJump start %lu", GetCurrentThreadId());
    SetEnvironmentVariableW(L"SteamAppId", L"2686570");
    SetEnvironmentVariableW(L"SteamGameId", L"2686570");
    auto engine = LoadLibraryW((wstring(path) + L"\\UnityPlayer.dll").c_str());
    using Main = int(WINAPI*)(HINSTANCE, HINSTANCE, LPWSTR, int);
    auto entry = engine ? (Main)GetProcAddress(engine, "UnityMain") : nullptr;
    if (!entry) {
        MessageBoxW(nullptr, tr(L"无法加载 UnityPlayer.dll", L"Could not load UnityPlayer.dll."),
                    L"MapJump", MB_ICONERROR);
        return 1;
    }
    started = GetTickCount64();
    auto id = SetTimer(nullptr, 0, 20, timer);
    int rc = entry(instance, nullptr, cmd, show);
    KillTimer(nullptr, id);
    trace("exit %d", rc);
    if (logFile)
        fclose(logFile);
    return rc;
}
