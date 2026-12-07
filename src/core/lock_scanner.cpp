#include "core/lock_scanner.hpp"
#include "core/process_scanner.hpp"

#include <restartmanager.h>
#include <tlhelp32.h>

#include <filesystem>
#include <unordered_map>

namespace procray {

namespace {

std::string RmAppTypeToString(RM_APP_TYPE type) {
    switch (type) {
        case RmMainWindow:   return "MainWindow";
        case RmOtherWindow:  return "Window";
        case RmService:      return "Service";
        case RmExplorer:     return "Explorer";
        case RmConsole:      return "Console";
        case RmCritical:     return "Critical";
        default:             return "Process";
    }
}

struct RmSessionGuard {
    DWORD handle = 0;
    bool active = false;
    ~RmSessionGuard() {
        if (active) RmEndSession(handle);
    }
};

std::wstring NormalizeWinPath(const std::wstring& input) {
    std::wstring trimmed = input;
    while (!trimmed.empty() && (trimmed.front() == L' ' || trimmed.front() == L'"')) {
        trimmed.erase(trimmed.begin());
    }
    while (!trimmed.empty() && (trimmed.back() == L' ' || trimmed.back() == L'"')) {
        trimmed.pop_back();
    }
    if (trimmed.empty()) return {};

    DWORD needed = GetFullPathNameW(trimmed.c_str(), 0, nullptr, nullptr);
    if (needed == 0) return trimmed;
    std::wstring out(needed, L'\0');
    DWORD written = GetFullPathNameW(trimmed.c_str(), needed, out.data(), nullptr);
    if (written == 0 || written >= needed) return trimmed;
    out.resize(written);
    while (out.size() > 3 && (out.back() == L'\\' || out.back() == L'/')) {
        out.pop_back();
    }
    return out;
}

} // namespace

LockScanResult LockScanner::scan(const std::wstring& raw_path) {
    LockScanResult result{};
    const std::wstring full_path = NormalizeWinPath(raw_path);
    result.target_path = WideToUtf8(full_path);

    if (full_path.empty()) {
        result.error = "Path is empty.";
        return result;
    }

    const DWORD attrs = GetFileAttributesW(full_path.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES) {
        result.error = "Path does not exist or cannot be accessed.";
        return result;
    }

    result.is_directory = (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;
    const auto pid_map = ProcessScanner::build_pid_name_map();
    std::unordered_map<DWORD, LockHolder> holders_by_pid;

    // 1. Collect candidate files for Windows Restart Manager
    std::vector<std::wstring> files_to_check;
    if (!result.is_directory) {
        files_to_check.push_back(full_path);
    } else {
        namespace fs = std::filesystem;
        std::error_code ec;
        constexpr size_t kMaxFiles = 128;
        fs::recursive_directory_iterator it(
            fs::path(full_path), fs::directory_options::skip_permission_denied, ec);
        fs::recursive_directory_iterator end;
        while (!ec && it != end) {
            std::error_code f_ec;
            if (it->is_regular_file(f_ec) && !f_ec) {
                files_to_check.push_back(it->path().wstring());
                if (files_to_check.size() >= kMaxFiles) {
                    result.scan_truncated = true;
                    break;
                }
            }
            it.increment(ec);
        }
    }
    result.files_scanned = static_cast<uint32_t>(files_to_check.size());

    // 2. Query Windows Restart Manager in batches of 32 files
    if (!files_to_check.empty()) {
        RmSessionGuard guard{};
        WCHAR session_key[CCH_RM_SESSION_KEY + 1]{};
        DWORD rc = RmStartSession(&guard.handle, 0, session_key);
        if (rc == ERROR_SUCCESS) {
            guard.active = true;
            constexpr size_t kBatchSize = 32;
            for (size_t offset = 0; offset < files_to_check.size(); offset += kBatchSize) {
                size_t count = std::min(kBatchSize, files_to_check.size() - offset);
                std::vector<LPCWSTR> ptrs;
                ptrs.reserve(count);
                for (size_t i = 0; i < count; ++i) {
                    ptrs.push_back(files_to_check[offset + i].c_str());
                }
                RmRegisterResources(guard.handle, static_cast<UINT>(ptrs.size()), ptrs.data(), 0,
                                    nullptr, 0, nullptr);
            }

            UINT proc_info_needed = 0;
            UINT proc_info_count = 0;
            DWORD reboot_reasons = RmRebootReasonNone;
            rc = RmGetList(guard.handle, &proc_info_needed, &proc_info_count, nullptr,
                           &reboot_reasons);
            if (rc == ERROR_MORE_DATA && proc_info_needed > 0) {
                const UINT capped = std::min<UINT>(proc_info_needed, 1024u);
                std::vector<RM_PROCESS_INFO> infos(capped);
                proc_info_count = capped;
                rc = RmGetList(guard.handle, &proc_info_needed, &proc_info_count, infos.data(),
                               &reboot_reasons);
                if (rc == ERROR_SUCCESS) {
                    for (UINT i = 0; i < proc_info_count; ++i) {
                        const auto& pi = infos[i];
                        const DWORD pid = pi.Process.dwProcessId;
                        if (pid == 0 || pid == GetCurrentProcessId()) continue;

                        LockHolder h{};
                        h.pid = pid;
                        h.app_name = WideToUtf8(pi.strAppName);
                        h.app_type = RmAppTypeToString(pi.ApplicationType);
                        h.matched_resource = result.target_path;
                        if (auto it = pid_map.find(pid); it != pid_map.end()) {
                            h.process_name = it->second.first;
                            h.exe_path = it->second.second;
                        } else {
                            h.process_name = h.app_name;
                        }
                        h.is_critical = IsCriticalSystemProcess(pid, Utf8ToWide(h.process_name));
                        holders_by_pid.emplace(pid, std::move(h));
                    }
                }
            }
        }
    }

    // 3. Also check running executables & loaded DLL modules against target file or directory prefix
    const std::wstring target_lower = ToLowerWide(full_path);
    const std::wstring dir_prefix_lower =
        result.is_directory ? (target_lower + L"\\") : std::wstring{};

    auto matches_target = [&](const std::wstring& candidate_lower) -> bool {
        if (candidate_lower == target_lower) return true;
        if (result.is_directory && candidate_lower.size() > dir_prefix_lower.size() &&
            candidate_lower.compare(0, dir_prefix_lower.size(), dir_prefix_lower) == 0) {
            return true;
        }
        return false;
    };

    for (const auto& [pid, name_path] : pid_map) {
        if (pid == 0 || pid == GetCurrentProcessId()) continue;
        if (holders_by_pid.contains(pid)) continue;

        const std::wstring exe_w = Utf8ToWide(name_path.second);
        if (!exe_w.empty() && matches_target(ToLowerWide(exe_w))) {
            LockHolder h{};
            h.pid = pid;
            h.process_name = name_path.first;
            h.app_name = name_path.first;
            h.app_type = "Executable";
            h.exe_path = name_path.second;
            h.matched_resource = name_path.second;
            h.is_critical = IsCriticalSystemProcess(pid, Utf8ToWide(name_path.first));
            holders_by_pid.emplace(pid, std::move(h));
            continue;
        }

        // Check loaded DLLs inside the directory or matching the exact file
        UniqueHandle mod_h(
            CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid));
        if (!mod_h) continue;
        MODULEENTRY32W me{};
        me.dwSize = sizeof(me);
        if (Module32FirstW(mod_h.get(), &me)) {
            do {
                std::wstring mod_w(me.szExePath);
                if (matches_target(ToLowerWide(mod_w))) {
                    LockHolder h{};
                    h.pid = pid;
                    h.process_name = name_path.first;
                    h.app_name = name_path.first;
                    h.app_type = "LoadedModule";
                    h.exe_path = name_path.second;
                    h.matched_resource = WideToUtf8(mod_w);
                    h.is_critical = IsCriticalSystemProcess(pid, Utf8ToWide(name_path.first));
                    holders_by_pid.emplace(pid, std::move(h));
                    break;
                }
            } while (Module32NextW(mod_h.get(), &me));
        }
    }

    result.ok = true;
    result.holders.reserve(holders_by_pid.size());
    for (auto& [pid, holder] : holders_by_pid) {
        result.holders.push_back(std::move(holder));
    }
    return result;
}

JsonValue LockScanner::to_json(const LockScanResult& res) {
    JsonValue obj = JsonValue::make_object();
    obj.set("ok", res.ok);
    obj.set("is_directory", res.is_directory);
    obj.set("target_path", res.target_path);
    obj.set("error", res.error);
    obj.set("files_scanned", static_cast<uint64_t>(res.files_scanned));
    obj.set("scan_truncated", res.scan_truncated);
    obj.set("count", static_cast<uint64_t>(res.holders.size()));

    JsonValue arr = JsonValue::make_array();
    for (const auto& h : res.holders) {
        JsonValue item = JsonValue::make_object();
        item.set("pid", static_cast<uint64_t>(h.pid));
        item.set("process_name", h.process_name);
        item.set("app_name", h.app_name);
        item.set("app_type", h.app_type);
        item.set("exe_path", h.exe_path);
        item.set("matched_resource", h.matched_resource);
        item.set("is_critical", h.is_critical);
        arr.push_back(std::move(item));
    }
    obj.set("holders", std::move(arr));
    return obj;
}

} // namespace procray
