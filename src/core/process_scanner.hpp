#pragma once

#include "core/json.hpp"
#include "core/win_utils.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace procray {

struct ProcessInfo {
    DWORD pid = 0;
    DWORD parent_pid = 0;
    DWORD threads = 0;
    std::string name;
    std::string exe_path;
    double cpu_percent = 0.0;
    uint64_t private_bytes = 0;
    uint64_t working_set_bytes = 0;
    uint64_t io_bytes_per_sec = 0;
    uint64_t io_total_bytes = 0;
    bool is_hung = false;
    bool is_critical = false;
};

struct SystemSnapshot {
    double total_cpu_percent = 0.0;
    uint64_t total_ram_bytes = 0;
    uint64_t used_ram_bytes = 0;
    double ram_percent = 0.0;
    uint32_t logical_cores = 1;
    uint32_t process_count = 0;
    uint32_t hung_count = 0;
    bool is_elevated = false;
    std::vector<ProcessInfo> processes;
};

struct ProcessDetails {
    bool found = false;
    ProcessInfo base;
    uint64_t peak_working_set_bytes = 0;
    uint64_t io_read_bytes = 0;
    uint64_t io_write_bytes = 0;
    std::vector<std::string> window_titles;
    std::vector<std::string> modules;
    bool modules_access_denied = false;
};

struct KillResult {
    bool ok = false;
    DWORD pid = 0;
    std::string process_name;
    std::string message;
};

class ProcessScanner {
public:
    ProcessScanner();

    SystemSnapshot capture_snapshot();
    ProcessDetails inspect_process(DWORD pid);
    KillResult terminate_process(DWORD pid);

    // Lightweight map of pid -> {name, exe_path} for enriching port & lock scans.
    static std::unordered_map<DWORD, std::pair<std::string, std::string>> build_pid_name_map();

    static JsonValue snapshot_to_json(const SystemSnapshot& snap, size_t max_rows = 0,
                                      const std::string& filter = "",
                                      const std::string& sort_by = "cpu");
    static JsonValue details_to_json(const ProcessDetails& d);
    static JsonValue kill_result_to_json(const KillResult& r);

private:
    struct PrevProcSample {
        uint64_t creation_time = 0;
        uint64_t cpu_time_100ns = 0;
        uint64_t io_bytes = 0;
        uint64_t sample_qpc = 0;
    };

    uint32_t logical_cores_ = 1;
    uint64_t qpc_freq_ = 1;
    bool has_prev_sys_ = false;
    uint64_t prev_sys_idle_ = 0;
    uint64_t prev_sys_kernel_ = 0;
    uint64_t prev_sys_user_ = 0;
    std::unordered_map<DWORD, PrevProcSample> prev_procs_;
};

} // namespace procray
