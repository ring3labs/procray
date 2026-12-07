#include "core/process_scanner.hpp"

#include <psapi.h>
#include <tlhelp32.h>

#include <algorithm>
#include <cmath>
#include <unordered_set>

namespace procray {

namespace {

struct WindowCollectCtx {
    std::unordered_set<DWORD> hung_pids;
    DWORD target_pid = 0;
    std::vector<std::string> target_titles;
};

BOOL CALLBACK EnumWindowsCallback(HWND hwnd, LPARAM lparam) {
    auto* ctx = reinterpret_cast<WindowCollectCtx*>(lparam);
    if (!IsWindowVisible(hwnd)) return TRUE;

    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid == 0) return TRUE;

    if (IsHungAppWindow(hwnd)) {
        ctx->hung_pids.insert(pid);
    }

    if (ctx->target_pid != 0 && pid == ctx->target_pid && ctx->target_titles.size() < 16) {
        wchar_t title[256]{};
        int len = GetWindowTextW(hwnd, title, static_cast<int>(_countof(title)));
        if (len > 0) {
            ctx->target_titles.push_back(WideToUtf8(std::wstring_view(title, static_cast<size_t>(len))));
        }
    }
    return TRUE;
}

std::wstring QueryExePathFromHandle(HANDLE h) {
    if (!h) return {};
    std::wstring buf(MAX_PATH, L'\0');
    DWORD size = static_cast<DWORD>(buf.size());
    if (QueryFullProcessImageNameW(h, 0, buf.data(), &size)) {
        buf.resize(size);
        return buf;
    }
    if (GetLastError() == ERROR_INSUFFICIENT_BUFFER) {
        buf.resize(4096);
        size = static_cast<DWORD>(buf.size());
        if (QueryFullProcessImageNameW(h, 0, buf.data(), &size)) {
            buf.resize(size);
            return buf;
        }
    }
    return {};
}

} // namespace

ProcessScanner::ProcessScanner() {
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    logical_cores_ = std::max<uint32_t>(1u, static_cast<uint32_t>(si.dwNumberOfProcessors));

    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    qpc_freq_ = freq.QuadPart > 0 ? static_cast<uint64_t>(freq.QuadPart) : 10000000ULL;

    FILETIME idle{}, kernel{}, user{};
    if (GetSystemTimes(&idle, &kernel, &user)) {
        has_prev_sys_ = true;
        prev_sys_idle_ = FileTimeToU64(idle);
        prev_sys_kernel_ = FileTimeToU64(kernel);
        prev_sys_user_ = FileTimeToU64(user);
    }
}

SystemSnapshot ProcessScanner::capture_snapshot() {
    SystemSnapshot snap{};
    snap.logical_cores = logical_cores_;
    snap.is_elevated = IsProcessElevated();

    // 1. System memory
    MEMORYSTATUSEX ms{};
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        snap.total_ram_bytes = ms.ullTotalPhys;
        snap.used_ram_bytes = ms.ullTotalPhys >= ms.ullAvailPhys
                                  ? (ms.ullTotalPhys - ms.ullAvailPhys)
                                  : 0;
        if (ms.ullTotalPhys > 0) {
            snap.ram_percent =
                (static_cast<double>(snap.used_ram_bytes) / static_cast<double>(ms.ullTotalPhys)) *
                100.0;
        }
    }

    // 2. System CPU delta
    FILETIME idle_ft{}, kernel_ft{}, user_ft{};
    if (GetSystemTimes(&idle_ft, &kernel_ft, &user_ft)) {
        uint64_t idle = FileTimeToU64(idle_ft);
        uint64_t kernel = FileTimeToU64(kernel_ft);
        uint64_t user = FileTimeToU64(user_ft);
        if (has_prev_sys_) {
            uint64_t d_idle = idle >= prev_sys_idle_ ? (idle - prev_sys_idle_) : 0;
            uint64_t d_kernel = kernel >= prev_sys_kernel_ ? (kernel - prev_sys_kernel_) : 0;
            uint64_t d_user = user >= prev_sys_user_ ? (user - prev_sys_user_) : 0;
            uint64_t d_total = d_kernel + d_user;
            if (d_total > 0 && d_total >= d_idle) {
                snap.total_cpu_percent = std::clamp(
                    (static_cast<double>(d_total - d_idle) / static_cast<double>(d_total)) * 100.0,
                    0.0, 100.0);
            }
        }
        has_prev_sys_ = true;
        prev_sys_idle_ = idle;
        prev_sys_kernel_ = kernel;
        prev_sys_user_ = user;
    }

    // 3. Hung visible GUI windows
    WindowCollectCtx win_ctx{};
    EnumWindows(EnumWindowsCallback, reinterpret_cast<LPARAM>(&win_ctx));

    // 4. Fast single-pass Toolhelp process snapshot
    LARGE_INTEGER now_qpc_li{};
    QueryPerformanceCounter(&now_qpc_li);
    const uint64_t now_qpc = static_cast<uint64_t>(now_qpc_li.QuadPart);

    UniqueHandle snap_h(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snap_h) return snap;

    std::unordered_map<DWORD, PrevProcSample> next_prev;
    next_prev.reserve(prev_procs_.size() + 64);

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap_h.get(), &pe)) {
        do {
            ProcessInfo info{};
            info.pid = pe.th32ProcessID;
            info.parent_pid = pe.th32ParentProcessID;
            info.threads = pe.cntThreads;

            std::wstring exe_name_w(pe.szExeFile);
            info.name = WideToUtf8(exe_name_w);
            info.is_critical = IsCriticalSystemProcess(info.pid, exe_name_w);
            info.is_hung = win_ctx.hung_pids.contains(info.pid);
            if (info.is_hung) {
                ++snap.hung_count;
            }

            if (info.pid != 0) {
                UniqueHandle ph(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, info.pid));
                if (ph) {
                    std::wstring full_path_w = QueryExePathFromHandle(ph.get());
                    if (!full_path_w.empty()) {
                        info.exe_path = WideToUtf8(full_path_w);
                    }

                    PROCESS_MEMORY_COUNTERS_EX pmc{};
                    pmc.cb = sizeof(pmc);
                    if (K32GetProcessMemoryInfo(ph.get(),
                                                reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
                                                sizeof(pmc))) {
                        info.private_bytes = static_cast<uint64_t>(pmc.PrivateUsage);
                        info.working_set_bytes = static_cast<uint64_t>(pmc.WorkingSetSize);
                    }

                    uint64_t cur_io_bytes = 0;
                    IO_COUNTERS io{};
                    if (GetProcessIoCounters(ph.get(), &io)) {
                        cur_io_bytes = io.ReadTransferCount + io.WriteTransferCount;
                        info.io_total_bytes = cur_io_bytes;
                    }

                    FILETIME c_ft{}, e_ft{}, k_ft{}, u_ft{};
                    if (GetProcessTimes(ph.get(), &c_ft, &e_ft, &k_ft, &u_ft)) {
                        const uint64_t created = FileTimeToU64(c_ft);
                        const uint64_t cpu_100ns = FileTimeToU64(k_ft) + FileTimeToU64(u_ft);

                        if (auto it = prev_procs_.find(info.pid);
                            it != prev_procs_.end() && it->second.creation_time == created &&
                            now_qpc > it->second.sample_qpc) {
                            const double dt_sec =
                                static_cast<double>(now_qpc - it->second.sample_qpc) /
                                static_cast<double>(qpc_freq_);
                            if (dt_sec >= 0.05) {
                                if (cpu_100ns >= it->second.cpu_time_100ns) {
                                    const double cpu_sec =
                                        static_cast<double>(cpu_100ns - it->second.cpu_time_100ns) /
                                        1e7;
                                    info.cpu_percent = std::clamp(
                                        (cpu_sec / (dt_sec * static_cast<double>(logical_cores_))) *
                                            100.0,
                                        0.0, 100.0);
                                }
                                if (cur_io_bytes >= it->second.io_bytes) {
                                    info.io_bytes_per_sec = static_cast<uint64_t>(
                                        static_cast<double>(cur_io_bytes - it->second.io_bytes) /
                                        dt_sec);
                                }
                            }
                        }

                        next_prev[info.pid] =
                            PrevProcSample{created, cpu_100ns, cur_io_bytes, now_qpc};
                    }
                }
            }

            snap.processes.push_back(std::move(info));
        } while (Process32NextW(snap_h.get(), &pe));
    }

    prev_procs_ = std::move(next_prev);
    snap.process_count = static_cast<uint32_t>(snap.processes.size());
    return snap;
}

ProcessDetails ProcessScanner::inspect_process(DWORD pid) {
    ProcessDetails d{};
    UniqueHandle snap_h(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snap_h) return d;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap_h.get(), &pe)) {
        do {
            if (pe.th32ProcessID == pid) {
                d.found = true;
                d.base.pid = pe.th32ProcessID;
                d.base.parent_pid = pe.th32ParentProcessID;
                d.base.threads = pe.cntThreads;
                std::wstring name_w(pe.szExeFile);
                d.base.name = WideToUtf8(name_w);
                d.base.is_critical = IsCriticalSystemProcess(pid, name_w);
                break;
            }
        } while (Process32NextW(snap_h.get(), &pe));
    }

    if (!d.found) return d;

    WindowCollectCtx win_ctx{};
    win_ctx.target_pid = pid;
    EnumWindows(EnumWindowsCallback, reinterpret_cast<LPARAM>(&win_ctx));
    d.base.is_hung = win_ctx.hung_pids.contains(pid);
    d.window_titles = std::move(win_ctx.target_titles);

    if (pid != 0) {
        UniqueHandle ph(OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid));
        if (ph) {
            std::wstring full_path_w = QueryExePathFromHandle(ph.get());
            if (!full_path_w.empty()) {
                d.base.exe_path = WideToUtf8(full_path_w);
            }

            PROCESS_MEMORY_COUNTERS_EX pmc{};
            pmc.cb = sizeof(pmc);
            if (K32GetProcessMemoryInfo(ph.get(),
                                        reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&pmc),
                                        sizeof(pmc))) {
                d.base.private_bytes = static_cast<uint64_t>(pmc.PrivateUsage);
                d.base.working_set_bytes = static_cast<uint64_t>(pmc.WorkingSetSize);
                d.peak_working_set_bytes = static_cast<uint64_t>(pmc.PeakWorkingSetSize);
            }

            IO_COUNTERS io{};
            if (GetProcessIoCounters(ph.get(), &io)) {
                d.io_read_bytes = io.ReadTransferCount;
                d.io_write_bytes = io.WriteTransferCount;
                d.base.io_total_bytes = io.ReadTransferCount + io.WriteTransferCount;
            }
        }
    }

    // Enumerate loaded modules (bounded to 256)
    UniqueHandle mod_h(
        CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid));
    if (mod_h) {
        MODULEENTRY32W me{};
        me.dwSize = sizeof(me);
        if (Module32FirstW(mod_h.get(), &me)) {
            do {
                d.modules.push_back(WideToUtf8(me.szExePath));
                if (d.modules.size() >= 256) break;
            } while (Module32NextW(mod_h.get(), &me));
        }
    } else {
        d.modules_access_denied = true;
    }

    return d;
}

KillResult ProcessScanner::terminate_process(DWORD pid) {
    KillResult res{};
    res.pid = pid;

    std::wstring exe_name_w;
    bool found = false;
    {
        UniqueHandle snap_h(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
        if (snap_h) {
            PROCESSENTRY32W pe{};
            pe.dwSize = sizeof(pe);
            if (Process32FirstW(snap_h.get(), &pe)) {
                do {
                    if (pe.th32ProcessID == pid) {
                        exe_name_w = pe.szExeFile;
                        res.process_name = WideToUtf8(exe_name_w);
                        found = true;
                        break;
                    }
                } while (Process32NextW(snap_h.get(), &pe));
            }
        }
    }

    if (IsCriticalSystemProcess(pid, exe_name_w)) {
        res.ok = false;
        res.message = "Blocked: critical Windows system or self process cannot be terminated.";
        return res;
    }

    if (!found) {
        res.ok = false;
        res.message = "Process not found (may have already exited).";
        return res;
    }

    UniqueHandle ph(OpenProcess(PROCESS_TERMINATE | SYNCHRONIZE, FALSE, pid));
    if (!ph) {
        DWORD err = GetLastError();
        res.ok = false;
        if (err == ERROR_ACCESS_DENIED) {
            res.message = "Access denied. Run ProcRay as Administrator to terminate this process.";
        } else {
            res.message = "Failed to open process (Win32 error " + std::to_string(err) + ").";
        }
        return res;
    }

    if (!TerminateProcess(ph.get(), 1)) {
        DWORD err = GetLastError();
        res.ok = false;
        res.message = "TerminateProcess failed (Win32 error " + std::to_string(err) + ").";
        return res;
    }

    WaitForSingleObject(ph.get(), 1500);
    res.ok = true;
    res.message = "Process terminated.";
    return res;
}

std::unordered_map<DWORD, std::pair<std::string, std::string>>
ProcessScanner::build_pid_name_map() {
    std::unordered_map<DWORD, std::pair<std::string, std::string>> result;
    result.reserve(256);

    UniqueHandle snap_h(CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0));
    if (!snap_h) return result;

    PROCESSENTRY32W pe{};
    pe.dwSize = sizeof(pe);
    if (Process32FirstW(snap_h.get(), &pe)) {
        do {
            std::string name = WideToUtf8(pe.szExeFile);
            std::string path;
            if (pe.th32ProcessID != 0) {
                UniqueHandle ph(
                    OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID));
                if (ph) {
                    std::wstring wp = QueryExePathFromHandle(ph.get());
                    if (!wp.empty()) path = WideToUtf8(wp);
                }
            }
            result.emplace(pe.th32ProcessID, std::make_pair(std::move(name), std::move(path)));
        } while (Process32NextW(snap_h.get(), &pe));
    }
    return result;
}

JsonValue ProcessScanner::snapshot_to_json(const SystemSnapshot& snap, size_t max_rows,
                                           const std::string& filter, const std::string& sort_by) {
    std::vector<const ProcessInfo*> filtered;
    filtered.reserve(snap.processes.size());

    const std::string filter_lower = ToLowerAscii(filter);
    for (const auto& p : snap.processes) {
        if (!filter_lower.empty()) {
            std::string name_l = ToLowerAscii(p.name);
            std::string path_l = ToLowerAscii(p.exe_path);
            std::string pid_s = std::to_string(p.pid);
            if (name_l.find(filter_lower) == std::string::npos &&
                path_l.find(filter_lower) == std::string::npos &&
                pid_s.find(filter_lower) == std::string::npos) {
                continue;
            }
        }
        filtered.push_back(&p);
    }

    auto sort_mode = ToLowerAscii(sort_by);
    std::sort(filtered.begin(), filtered.end(), [&](const ProcessInfo* a, const ProcessInfo* b) {
        if (a->is_hung != b->is_hung) return a->is_hung > b->is_hung;
        if (sort_mode == "ram" || sort_mode == "mem") {
            if (a->private_bytes != b->private_bytes) return a->private_bytes > b->private_bytes;
            return a->working_set_bytes > b->working_set_bytes;
        }
        if (sort_mode == "io") {
            if (a->io_bytes_per_sec != b->io_bytes_per_sec)
                return a->io_bytes_per_sec > b->io_bytes_per_sec;
            return a->io_total_bytes > b->io_total_bytes;
        }
        if (sort_mode == "pid") {
            return a->pid < b->pid;
        }
        if (sort_mode == "name") {
            return ToLowerAscii(a->name) < ToLowerAscii(b->name);
        }
        // Default: cpu desc, then private_bytes desc
        if (std::abs(a->cpu_percent - b->cpu_percent) > 0.05) {
            return a->cpu_percent > b->cpu_percent;
        }
        return a->private_bytes > b->private_bytes;
    });

    if (max_rows > 0 && filtered.size() > max_rows) {
        filtered.resize(max_rows);
    }

    JsonValue root = JsonValue::make_object();
    root.set("total_cpu_percent", snap.total_cpu_percent);
    root.set("total_ram_bytes", snap.total_ram_bytes);
    root.set("used_ram_bytes", snap.used_ram_bytes);
    root.set("ram_percent", snap.ram_percent);
    root.set("logical_cores", snap.logical_cores);
    root.set("process_count", snap.process_count);
    root.set("hung_count", snap.hung_count);
    root.set("is_elevated", snap.is_elevated);

    JsonValue arr = JsonValue::make_array();
    for (const auto* p : filtered) {
        JsonValue item = JsonValue::make_object();
        item.set("pid", static_cast<uint64_t>(p->pid));
        item.set("parent_pid", static_cast<uint64_t>(p->parent_pid));
        item.set("threads", static_cast<uint64_t>(p->threads));
        item.set("name", p->name);
        item.set("exe_path", p->exe_path);
        item.set("cpu_percent", p->cpu_percent);
        item.set("private_bytes", p->private_bytes);
        item.set("working_set_bytes", p->working_set_bytes);
        item.set("io_bytes_per_sec", p->io_bytes_per_sec);
        item.set("io_total_bytes", p->io_total_bytes);
        item.set("is_hung", p->is_hung);
        item.set("is_critical", p->is_critical);
        arr.push_back(std::move(item));
    }
    root.set("processes", std::move(arr));
    return root;
}

JsonValue ProcessScanner::details_to_json(const ProcessDetails& d) {
    JsonValue obj = JsonValue::make_object();
    obj.set("found", d.found);
    if (!d.found) return obj;

    obj.set("pid", static_cast<uint64_t>(d.base.pid));
    obj.set("parent_pid", static_cast<uint64_t>(d.base.parent_pid));
    obj.set("threads", static_cast<uint64_t>(d.base.threads));
    obj.set("name", d.base.name);
    obj.set("exe_path", d.base.exe_path);
    obj.set("private_bytes", d.base.private_bytes);
    obj.set("working_set_bytes", d.base.working_set_bytes);
    obj.set("peak_working_set_bytes", d.peak_working_set_bytes);
    obj.set("io_read_bytes", d.io_read_bytes);
    obj.set("io_write_bytes", d.io_write_bytes);
    obj.set("is_hung", d.base.is_hung);
    obj.set("is_critical", d.base.is_critical);
    obj.set("modules_access_denied", d.modules_access_denied);

    JsonValue titles = JsonValue::make_array();
    for (const auto& t : d.window_titles) titles.push_back(t);
    obj.set("window_titles", std::move(titles));

    JsonValue mods = JsonValue::make_array();
    for (const auto& m : d.modules) mods.push_back(m);
    obj.set("modules", std::move(mods));
    return obj;
}

JsonValue ProcessScanner::kill_result_to_json(const KillResult& r) {
    JsonValue obj = JsonValue::make_object();
    obj.set("ok", r.ok);
    obj.set("pid", static_cast<uint64_t>(r.pid));
    obj.set("process_name", r.process_name);
    obj.set("message", r.message);
    return obj;
}

} // namespace procray
