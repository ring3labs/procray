#include "core/port_scanner.hpp"
#include "core/process_scanner.hpp"

#include <iphlpapi.h>

#include <algorithm>
#include <cstring>

namespace procray {

namespace {

std::string TcpStateToString(DWORD state) {
    switch (state) {
        case MIB_TCP_STATE_CLOSED:     return "CLOSED";
        case MIB_TCP_STATE_LISTEN:     return "LISTEN";
        case MIB_TCP_STATE_SYN_SENT:   return "SYN_SENT";
        case MIB_TCP_STATE_SYN_RCVD:   return "SYN_RCVD";
        case MIB_TCP_STATE_ESTAB:      return "ESTABLISHED";
        case MIB_TCP_STATE_FIN_WAIT1:  return "FIN_WAIT1";
        case MIB_TCP_STATE_FIN_WAIT2:  return "FIN_WAIT2";
        case MIB_TCP_STATE_CLOSE_WAIT: return "CLOSE_WAIT";
        case MIB_TCP_STATE_CLOSING:    return "CLOSING";
        case MIB_TCP_STATE_LAST_ACK:   return "LAST_ACK";
        case MIB_TCP_STATE_TIME_WAIT:  return "TIME_WAIT";
        case MIB_TCP_STATE_DELETE_TCB: return "DELETE_TCB";
        default:                       return "UNKNOWN";
    }
}

std::string FormatIpv4(DWORD raw_addr) {
    IN_ADDR addr{};
    addr.S_un.S_addr = raw_addr;
    wchar_t buf[64]{};
    if (InetNtopW(AF_INET, &addr, buf, _countof(buf))) {
        return WideToUtf8(buf);
    }
    return "0.0.0.0";
}

std::string FormatIpv6(const UCHAR raw_addr[16]) {
    IN6_ADDR addr{};
    std::memcpy(&addr, raw_addr, 16);
    wchar_t buf[96]{};
    if (InetNtopW(AF_INET6, &addr, buf, _countof(buf))) {
        return WideToUtf8(buf);
    }
    return "::";
}

void EnrichEntry(PortEntry& e,
                 const std::unordered_map<DWORD, std::pair<std::string, std::string>>& pid_map) {
    if (auto it = pid_map.find(e.pid); it != pid_map.end()) {
        e.process_name = it->second.first;
        e.exe_path = it->second.second;
    } else if (e.pid == 0) {
        e.process_name = "System Idle";
    } else if (e.pid == 4) {
        e.process_name = "System";
    } else {
        e.process_name = "PID " + std::to_string(e.pid);
    }
    e.is_critical = IsCriticalSystemProcess(e.pid, Utf8ToWide(e.process_name));
}

} // namespace

std::vector<PortEntry> PortScanner::scan(uint16_t filter_port, bool listening_only,
                                         DWORD filter_pid) {
    std::vector<PortEntry> entries;
    const auto pid_map = ProcessScanner::build_pid_name_map();

    auto accept = [&](const PortEntry& e) {
        if (filter_port != 0 && e.local_port != filter_port && e.remote_port != filter_port) {
            return false;
        }
        if (filter_pid != 0 && e.pid != filter_pid) {
            return false;
        }
        if (listening_only && e.state != "LISTEN" && e.state != "UDP") {
            return false;
        }
        return true;
    };

    // 1. TCP IPv4
    {
        DWORD size = 0;
        std::vector<BYTE> buf;
        for (int attempt = 0; attempt < 5; ++attempt) {
            DWORD rc = GetExtendedTcpTable(buf.empty() ? nullptr : buf.data(), &size, FALSE,
                                           AF_INET, TCP_TABLE_OWNER_PID_ALL, 0);
            if (rc == ERROR_INSUFFICIENT_BUFFER && size > 0) {
                buf.resize(size + 4096);
                continue;
            }
            if (rc == NO_ERROR && size >= sizeof(DWORD)) {
                const auto* table = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(buf.data());
                for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                    const auto& row = table->table[i];
                    PortEntry e{};
                    e.protocol = "TCP";
                    e.local_addr = FormatIpv4(row.dwLocalAddr);
                    e.local_port = ntohs(static_cast<u_short>(row.dwLocalPort));
                    e.remote_addr = FormatIpv4(row.dwRemoteAddr);
                    e.remote_port = (row.dwState == MIB_TCP_STATE_LISTEN)
                                        ? 0
                                        : ntohs(static_cast<u_short>(row.dwRemotePort));
                    e.state = TcpStateToString(row.dwState);
                    e.pid = row.dwOwningPid;
                    if (accept(e)) {
                        EnrichEntry(e, pid_map);
                        entries.push_back(std::move(e));
                    }
                }
            }
            break;
        }
    }

    // 2. TCP IPv6
    {
        DWORD size = 0;
        std::vector<BYTE> buf;
        for (int attempt = 0; attempt < 5; ++attempt) {
            DWORD rc = GetExtendedTcpTable(buf.empty() ? nullptr : buf.data(), &size, FALSE,
                                           AF_INET6, TCP_TABLE_OWNER_PID_ALL, 0);
            if (rc == ERROR_INSUFFICIENT_BUFFER && size > 0) {
                buf.resize(size + 4096);
                continue;
            }
            if (rc == NO_ERROR && size >= sizeof(DWORD)) {
                const auto* table = reinterpret_cast<const MIB_TCP6TABLE_OWNER_PID*>(buf.data());
                for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                    const auto& row = table->table[i];
                    PortEntry e{};
                    e.protocol = "TCP6";
                    e.local_addr = FormatIpv6(row.ucLocalAddr);
                    e.local_port = ntohs(static_cast<u_short>(row.dwLocalPort));
                    e.remote_addr = FormatIpv6(row.ucRemoteAddr);
                    e.remote_port = (row.dwState == MIB_TCP_STATE_LISTEN)
                                        ? 0
                                        : ntohs(static_cast<u_short>(row.dwRemotePort));
                    e.state = TcpStateToString(row.dwState);
                    e.pid = row.dwOwningPid;
                    if (accept(e)) {
                        EnrichEntry(e, pid_map);
                        entries.push_back(std::move(e));
                    }
                }
            }
            break;
        }
    }

    // 3. UDP IPv4
    {
        DWORD size = 0;
        std::vector<BYTE> buf;
        for (int attempt = 0; attempt < 5; ++attempt) {
            DWORD rc = GetExtendedUdpTable(buf.empty() ? nullptr : buf.data(), &size, FALSE,
                                           AF_INET, UDP_TABLE_OWNER_PID, 0);
            if (rc == ERROR_INSUFFICIENT_BUFFER && size > 0) {
                buf.resize(size + 4096);
                continue;
            }
            if (rc == NO_ERROR && size >= sizeof(DWORD)) {
                const auto* table = reinterpret_cast<const MIB_UDPTABLE_OWNER_PID*>(buf.data());
                for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                    const auto& row = table->table[i];
                    PortEntry e{};
                    e.protocol = "UDP";
                    e.local_addr = FormatIpv4(row.dwLocalAddr);
                    e.local_port = ntohs(static_cast<u_short>(row.dwLocalPort));
                    e.remote_addr = "*";
                    e.remote_port = 0;
                    e.state = "UDP";
                    e.pid = row.dwOwningPid;
                    if (accept(e)) {
                        EnrichEntry(e, pid_map);
                        entries.push_back(std::move(e));
                    }
                }
            }
            break;
        }
    }

    // 4. UDP IPv6
    {
        DWORD size = 0;
        std::vector<BYTE> buf;
        for (int attempt = 0; attempt < 5; ++attempt) {
            DWORD rc = GetExtendedUdpTable(buf.empty() ? nullptr : buf.data(), &size, FALSE,
                                           AF_INET6, UDP_TABLE_OWNER_PID, 0);
            if (rc == ERROR_INSUFFICIENT_BUFFER && size > 0) {
                buf.resize(size + 4096);
                continue;
            }
            if (rc == NO_ERROR && size >= sizeof(DWORD)) {
                const auto* table = reinterpret_cast<const MIB_UDP6TABLE_OWNER_PID*>(buf.data());
                for (DWORD i = 0; i < table->dwNumEntries; ++i) {
                    const auto& row = table->table[i];
                    PortEntry e{};
                    e.protocol = "UDP6";
                    e.local_addr = FormatIpv6(row.ucLocalAddr);
                    e.local_port = ntohs(static_cast<u_short>(row.dwLocalPort));
                    e.remote_addr = "*";
                    e.remote_port = 0;
                    e.state = "UDP";
                    e.pid = row.dwOwningPid;
                    if (accept(e)) {
                        EnrichEntry(e, pid_map);
                        entries.push_back(std::move(e));
                    }
                }
            }
            break;
        }
    }

    std::sort(entries.begin(), entries.end(), [](const PortEntry& a, const PortEntry& b) {
        int rank_a = (a.state == "LISTEN") ? 0 : (a.state == "ESTABLISHED" ? 1 : 2);
        int rank_b = (b.state == "LISTEN") ? 0 : (b.state == "ESTABLISHED" ? 1 : 2);
        if (rank_a != rank_b) return rank_a < rank_b;
        if (a.local_port != b.local_port) return a.local_port < b.local_port;
        return a.protocol < b.protocol;
    });

    return entries;
}

JsonValue PortScanner::to_json(const std::vector<PortEntry>& entries) {
    JsonValue root = JsonValue::make_object();
    root.set("count", static_cast<uint64_t>(entries.size()));
    JsonValue arr = JsonValue::make_array();
    for (const auto& e : entries) {
        JsonValue item = JsonValue::make_object();
        item.set("protocol", e.protocol);
        item.set("local_addr", e.local_addr);
        item.set("local_port", static_cast<uint64_t>(e.local_port));
        item.set("remote_addr", e.remote_addr);
        item.set("remote_port", static_cast<uint64_t>(e.remote_port));
        item.set("state", e.state);
        item.set("pid", static_cast<uint64_t>(e.pid));
        item.set("process_name", e.process_name);
        item.set("exe_path", e.exe_path);
        item.set("is_critical", e.is_critical);
        arr.push_back(std::move(item));
    }
    root.set("ports", std::move(arr));
    return root;
}

} // namespace procray
