#pragma once
static HWND hintWindow;
static ULONGLONG hintUntil;
static wstring hintText;
LRESULT CALLBACK paintHint(HWND h, UINT msg, WPARAM w, LPARAM l) {
    if (msg != WM_PAINT)
        return DefWindowProcW(h, msg, w, l);
    PAINTSTRUCT ps;
    HDC dc = BeginPaint(h, &ps);
    RECT rect;
    GetClientRect(h, &rect);
    auto brush = CreateSolidBrush(RGB(24, 31, 49));
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
    auto font = CreateFontW(-19, 0, 0, 0, FW_MEDIUM, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0,
                            L"Microsoft YaHei UI");
    auto old = SelectObject(dc, font);
    SetTextColor(dc, RGB(253, 239, 191));
    SetBkMode(dc, TRANSPARENT);
    DrawTextW(dc, hintText.c_str(), -1, &rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    SelectObject(dc, old);
    DeleteObject(font);
    EndPaint(h, &ps);
    return 0;
}
HWND gameWindow() {
    HWND h = GetForegroundWindow();
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    return pid == GetCurrentProcessId() ? h : nullptr;
}
void hint(const wchar_t* text) {
    HWND owner = gameWindow();
    if (!owner)
        return;
    if (!hintWindow) {
        WNDCLASSW wc{};
        wc.hInstance = GetModuleHandleW(nullptr);
        wc.lpfnWndProc = paintHint;
        wc.lpszClassName = L"JamJumpNotice";
        RegisterClassW(&wc);
        hintWindow = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW, wc.lpszClassName, L"",
            WS_POPUP, 0, 0, 0, 0, owner, nullptr, wc.hInstance, nullptr);
        SetLayeredWindowAttributes(hintWindow, 0, 230, LWA_ALPHA);
    }
    RECT r;
    GetClientRect(owner, &r);
    POINT pt{r.right / 2, r.bottom / 10};
    ClientToScreen(owner, &pt);
    hintText = text;
    hintUntil = GetTickCount64() + 2500;
    SetWindowPos(hintWindow, HWND_TOP, pt.x - 240, pt.y, 480, 44, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    InvalidateRect(hintWindow, nullptr, TRUE);
}
