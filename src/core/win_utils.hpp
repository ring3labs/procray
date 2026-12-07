#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <shellapi.h>

#include <algorithm>
#include <array>
#include <cwctype>
#include <string>
#include <string_view>

namespace procray {

class UniqueHandle {
public:
    UniqueHandle() noexcept = default;
    explicit UniqueHandle(HANDLE h) noexcept : h_(h) {}
    ~UniqueHandle() { reset(); }

    UniqueHandle(const UniqueHandle&) = delete;
    UniqueHandle& operator=(const UniqueHandle&) = delete;

    UniqueHandle(UniqueHandle&& other) noexcept : h_(other.h_) {
        other.h_ = nullptr;
    }
    UniqueHandle& operator=(UniqueHandle&& other) noexcept {
        if (this != &other) {
            reset();
            h_ = other.h_;
            other.h_ = nullptr;
        }
        return *this;
    }

    HANDLE get() const noexcept { return h_; }
    bool valid() const noexcept { return h_ != nullptr && h_ != INVALID_HANDLE_VALUE; }
    explicit operator bool() const noexcept { return valid(); }

    void reset(HANDLE nh = nullptr) noexcept {
        if (valid()) {
            CloseHandle(h_);
        }
        h_ = nh;
    }

private:
    HANDLE h_ = nullptr;
};

inline std::string WideToUtf8(std::wstring_view ws) {
    if (ws.empty()) return {};
    int needed = WideCharToMultiByte(
        CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()),
        nullptr, 0, nullptr, nullptr);
    if (needed <= 0) return {};
    std::string out(static_cast<size_t>(needed), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, ws.data(), static_cast<int>(ws.size()),
        out.data(), needed, nullptr, nullptr);
    return out;
}

inline std::wstring Utf8ToWide(std::string_view s) {
    if (s.empty()) return {};
    int needed = MultiByteToWideChar(
        CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
        nullptr, 0);
    if (needed <= 0) return {};
    std::wstring out(static_cast<size_t>(needed), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
        out.data(), needed);
    return out;
}

inline std::wstring ToLowerWide(std::wstring_view ws) {
    std::wstring res(ws);
    std::transform(res.begin(), res.end(), res.begin(),
                   [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    return res;
}

inline std::string ToLowerAscii(std::string_view s) {
    std::string res(s);
    for (char& c : res) {
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
    }
    return res;
}

inline bool IsProcessElevated() {
    HANDLE raw_token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &raw_token)) {
        return false;
    }
    UniqueHandle token(raw_token);
    TOKEN_ELEVATION elev{};
    DWORD ret_len = 0;
    if (!GetTokenInformation(token.get(), TokenElevation, &elev, sizeof(elev), &ret_len)) {
        return false;
    }
    return elev.TokenIsElevated != 0;
}

inline std::wstring GetSelfExePath() {
    std::wstring buf(MAX_PATH, L'\0');
    for (;;) {
        DWORD len = GetModuleFileNameW(nullptr, buf.data(), static_cast<DWORD>(buf.size()));
        if (len == 0) return {};
        if (len < buf.size() - 1) {
            buf.resize(len);
            return buf;
        }
        buf.resize(buf.size() * 2);
        if (buf.size() > 32768) return {};
    }
}

inline bool IsCriticalSystemProcess(DWORD pid, std::wstring_view exe_name) {
    if (pid == 0 || pid == 4 || pid == GetCurrentProcessId()) {
        return true;
    }
    const std::wstring lower = ToLowerWide(exe_name);
    static constexpr std::array<std::wstring_view, 12> kProtected = {
        L"system",
        L"system idle process",
        L"registry",
        L"memory compression",
        L"smss.exe",
        L"csrss.exe",
        L"wininit.exe",
        L"services.exe",
        L"lsass.exe",
        L"winlogon.exe",
        L"fontdrvhost.exe",
        L"dwm.exe",
    };
    for (auto name : kProtected) {
        if (lower == name) return true;
    }
    return false;
}

inline bool RevealInExplorer(const std::wstring& path) {
    if (path.empty()) return false;
    DWORD attrs = GetFileAttributesW(path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) return false;
    std::wstring arg = L"/select,\"" + path + L"\"";
    auto res = reinterpret_cast<intptr_t>(
        ShellExecuteW(nullptr, L"open", L"explorer.exe", arg.c_str(), nullptr, SW_SHOWNORMAL));
    return res > 32;
}

inline uint64_t FileTimeToU64(const FILETIME& ft) noexcept {
    ULARGE_INTEGER ui{};
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    return ui.QuadPart;
}

} // namespace procray
