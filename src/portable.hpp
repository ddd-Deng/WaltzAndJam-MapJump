#pragma once
#include <winioctl.h>
#include <cstddef>

// Unity looks for <executable stem>_Data before initializing IL2CPP.
// A directory junction works on NTFS without requiring Developer Mode.
namespace portable {
constexpr auto data = L"WaltzAndJam_Data";
constexpr auto alias = L"MapJump_Data";

inline bool sameDirectory(const wchar_t* a, const wchar_t* b) {
    auto info = [](const wchar_t* path, BY_HANDLE_FILE_INFORMATION& id) {
        HANDLE h =
            CreateFileW(path, FILE_READ_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                        nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
        if (h == INVALID_HANDLE_VALUE)
            return false;
        bool ok = GetFileInformationByHandle(h, &id);
        CloseHandle(h);
        return ok && (id.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY);
    };
    BY_HANDLE_FILE_INFORMATION x{}, y{};
    return info(a, x) && info(b, y) && x.dwVolumeSerialNumber == y.dwVolumeSerialNumber &&
           x.nFileIndexHigh == y.nFileIndexHigh && x.nFileIndexLow == y.nFileIndexLow;
}

inline bool makeJunction(const wstring& target) {
    // REPARSE_DATA_BUFFER for IO_REPARSE_TAG_MOUNT_POINT. Lengths are bytes
    // excluding each trailing zero. Offsets are relative to the string buffer.
    struct Mount {
        DWORD tag;
        WORD length, reserved, subOffset, subLength, printOffset, printLength;
        wchar_t names[2 * MAX_PATH + 8];
    } m{};
    static_assert(offsetof(Mount, names) == 16);
    const wstring nt = L"\\??\\" + target;
    const size_t chars = nt.size() + 1 + target.size() + 1;
    if (chars > size(m.names))
        return false;
    m.tag = IO_REPARSE_TAG_MOUNT_POINT;
    m.length = WORD(8 + chars * sizeof(wchar_t));
    m.subLength = WORD(nt.size() * sizeof(wchar_t));
    m.printOffset = m.subLength + sizeof(wchar_t);
    m.printLength = WORD(target.size() * sizeof(wchar_t));
    copy(nt.begin(), nt.end(), m.names);
    copy(target.begin(), target.end(), m.names + nt.size() + 1);
    // Never convert a pre-existing directory, even if it is empty.
    if (!CreateDirectoryW(alias, nullptr))
        return false;
    HANDLE h = CreateFileW(alias, GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                           FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    DWORD written = 0;
    bool ok = DeviceIoControl(h, FSCTL_SET_REPARSE_POINT, &m, 8 + m.length, nullptr, 0, &written, nullptr);
    CloseHandle(h);
    return ok;
}

inline const wchar_t* prepare(const wstring& folder) {
    for (auto file : {L"WaltzAndJam.exe", L"UnityPlayer.dll", L"GameAssembly.dll",
                      L"WaltzAndJam_Data\\resources.assets", L"WaltzAndJam_Data\\globalgamemanagers"}) {
        DWORD flags = GetFileAttributesW(file);
        if (flags == INVALID_FILE_ATTRIBUTES || (flags & FILE_ATTRIBUTE_DIRECTORY))
            return tr(L"请先解压，再把 MapJump.exe 放到 WaltzAndJam.exe 所在文件夹，和它并排放置。",
                      L"Extract the ZIP and put MapJump.exe next to WaltzAndJam.exe in the game folder.");
    }
    if (GetFileAttributesW(alias) != INVALID_FILE_ATTRIBUTES) {
        if (sameDirectory(data, alias))
            return nullptr;
        return tr(
            L"当前目录已有其他 MapJump_Data，未对它做任何更改。请检查它是否指向本目录的 WaltzAndJam_Data。",
            L"MapJump_Data already exists and has been left untouched. Check that it points to "
            L"WaltzAndJam_Data in this folder.");
    }
    if (!makeJunction(folder + L"\\" + data) || !sameDirectory(data, alias))
        return tr(L"无法建立 MapJump_Data 目录联接。请确认游戏位于本地 NTFS "
                  L"磁盘，且当前账户可在游戏目录创建文件夹。",
                  L"Could not create the MapJump_Data junction. Use a local NTFS drive and check write "
                  L"access to the game folder.");
    return nullptr;
}
} // namespace portable
