#pragma once

#include "core/json.hpp"
#include "core/win_utils.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace procray {

struct LockHolder {
    DWORD pid = 0;
    std::string process_name;
    std::string app_name;
    std::string app_type; // "MainWindow", "Console", "Service", "Explorer", "LoadedModule", "Executable"
    std::string exe_path;
    std::string matched_resource;
    bool is_critical = false;
};

struct LockScanResult {
    bool ok = false;
    bool is_directory = false;
    std::string target_path;
    std::string error;
    uint32_t files_scanned = 0;
    bool scan_truncated = false;
    std::vector<LockHolder> holders;
};

class LockScanner {
public:
    static LockScanResult scan(const std::wstring& raw_path);
    static JsonValue to_json(const LockScanResult& res);
};

} // namespace procray
