#pragma once
#include <windows.h>

inline const wchar_t* tr(const wchar_t* zh, const wchar_t* en) {
    return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_CHINESE ? zh : en;
}
