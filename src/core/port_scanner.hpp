#pragma once

#include "core/json.hpp"
#include "core/win_utils.hpp"

#include <cstdint>
#include <string>
#include <vector>

namespace procray {

struct PortEntry {
    std::string protocol; // "TCP", "TCP6", "UDP", "UDP6"
    std::string local_addr;
    uint16_t local_port = 0;
    std::string remote_addr;
    uint16_t remote_port = 0;
    std::string state; // "LISTEN", "ESTABLISHED", "UDP", ...
    DWORD pid = 0;
    std::string process_name;
    std::string exe_path;
    bool is_critical = false;
};

class PortScanner {
public:
    static std::vector<PortEntry> scan(uint16_t filter_port = 0, bool listening_only = false,
                                       DWORD filter_pid = 0);
    static JsonValue to_json(const std::vector<PortEntry>& entries);
};

} // namespace procray
