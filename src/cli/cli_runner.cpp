#include "cli/cli_runner.hpp"
#include "core/hardware_monitor.hpp"
#include "core/json.hpp"
#include "core/lock_scanner.hpp"
#include "core/port_scanner.hpp"
#include "core/process_scanner.hpp"
#include "core/updater.hpp"
#include "core/win_utils.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <iomanip>
#include <sstream>

namespace procray {

namespace {

class ConsoleWriter {
public:
    ConsoleWriter() {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        if (h && h != INVALID_HANDLE_VALUE && GetFileType(h) != FILE_TYPE_UNKNOWN) {
            out_ = h;
            owns_ = false;
            return;
        }
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
            attached_ = true;
            SetConsoleOutputCP(CP_UTF8);
            HANDLE con = CreateFileW(L"CONOUT$", GENERIC_WRITE, FILE_SHARE_WRITE, nullptr,
                                     OPEN_EXISTING, 0, nullptr);
            if (con && con != INVALID_HANDLE_VALUE) {
                out_ = con;
                owns_ = true;
            }
        }
    }

    ~ConsoleWriter() {
        if (owns_ && out_ && out_ != INVALID_HANDLE_VALUE) {
            CloseHandle(out_);
        }
        if (attached_) {
            FreeConsole();
        }
    }

    void write(std::string_view text) const {
        if (!out_ || out_ == INVALID_HANDLE_VALUE || text.empty()) return;
        const char* p = text.data();
        size_t rem = text.size();
        while (rem > 0) {
            DWORD chunk = static_cast<DWORD>(std::min<size_t>(rem, 65536));
            DWORD written = 0;
            if (!WriteFile(out_, p, chunk, &written, nullptr) || written == 0) break;
            p += written;
            rem -= written;
        }
    }

    void writeln(std::string_view text) const {
        write(text);
        write("\n");
    }

private:
    HANDLE out_ = nullptr;
    bool owns_ = false;
    bool attached_ = false;
};

std::string FormatBytes(uint64_t bytes) {
    char buf[48];
    if (bytes >= (1ULL << 30)) {
        std::snprintf(buf, sizeof(buf), "%.2f GB", static_cast<double>(bytes) / (1024.0 * 1024.0 * 1024.0));
    } else if (bytes >= (1ULL << 20)) {
        std::snprintf(buf, sizeof(buf), "%.1f MB", static_cast<double>(bytes) / (1024.0 * 1024.0));
    } else if (bytes >= (1ULL << 10)) {
        std::snprintf(buf, sizeof(buf), "%.1f KB", static_cast<double>(bytes) / 1024.0);
    } else {
        std::snprintf(buf, sizeof(buf), "%llu B", static_cast<unsigned long long>(bytes));
    }
    return buf;
}

void PrintHelp(const ConsoleWriter& out) {
    out.writeln(
        std::string("ProcRay v") + kProcRayVersion + " — Zero-bloat Windows process, file-lock & port X-ray (ring3labs)\n"
        "\n"
        "Usage:\n"
        "  procray [--tray]                       Launch interactive native GUI (or hidden in tray)\n"
        "  procray ps [--top N] [--filter TEXT] [--sort cpu|ram|io] [--json]\n"
        "  procray hw [--fast] [--json]           Live GPU, SSD/HDD, Network, CPU & Power telemetry\n"
        "  procray port [PORT] [--listen] [--json]\n"
        "  procray lock <FILE_OR_FOLDER> [--json]\n"
        "  procray inspect <PID> [--json]\n"
        "  procray kill <PID> [--json]\n"
        "  procray update [--check] [--json]      Check GitHub Releases for a newer version\n"
        "  procray --mcp                          Run Model Context Protocol stdio server\n"
        "  procray --version | --help\n");
}

} // namespace

int RunCliCommand(const std::vector<std::wstring>& args) {
    ConsoleWriter out;
    if (args.empty()) {
        PrintHelp(out);
        return 0;
    }

    const std::string cmd = ToLowerAscii(WideToUtf8(args[0]));
    bool as_json = false;
    for (size_t i = 1; i < args.size(); ++i) {
        if (ToLowerAscii(WideToUtf8(args[i])) == "--json") {
            as_json = true;
        }
    }

    if (cmd == "--help" || cmd == "-h" || cmd == "help") {
        PrintHelp(out);
        return 0;
    }

    if (cmd == "--version" || cmd == "-v" || cmd == "version") {
        if (as_json) {
            JsonValue j = JsonValue::make_object();
            j.set("name", "ProcRay");
            j.set("version", kProcRayVersion);
            j.set("org", "ring3labs");
            out.writeln(j.dump());
        } else {
            out.writeln(std::string("ProcRay ") + kProcRayVersion + " (ring3labs)");
        }
        return 0;
    }

    if (cmd == "hw" || cmd == "hardware" || cmd == "gpu" || cmd == "disks") {
        bool fast_mode = false;
        for (size_t i = 1; i < args.size(); ++i) {
            if (ToLowerAscii(WideToUtf8(args[i])) == "--fast") fast_mode = true;
        }
        HardwareMonitor hw;
        auto snap = hw.capture({});
        if (!fast_mode) {
            Sleep(220);
            snap = hw.capture({});
        }
        if (as_json) {
            out.writeln(HardwareMonitor::to_json(snap).dump());
            return 0;
        }
        std::ostringstream ss;
        ss << "CPU: " << snap.cpu_name;
        if (snap.cpu_clock_mhz > 0) {
            ss << " (" << std::fixed << std::setprecision(2)
               << (static_cast<double>(snap.cpu_clock_mhz) / 1000.0) << " GHz)";
        }
        if (snap.has_cpu_temp) {
            ss << " | " << snap.cpu_temp_c << " C";
            if (!snap.cpu_temp_source.empty()) ss << " [" << snap.cpu_temp_source << "]";
        }
        ss << "\nCommit: " << FormatBytes(snap.commit_used_bytes) << " / "
           << FormatBytes(snap.commit_limit_bytes) << "\n\nGPUs (" << snap.gpus.size() << "):\n";
        for (const auto& g : snap.gpus) {
            ss << "  - " << g.name << " | Load " << std::fixed << std::setprecision(1)
               << g.utilization_percent << "% | VRAM " << FormatBytes(g.vram_used_bytes)
               << " / " << FormatBytes(g.vram_total_bytes);
            if (g.has_temp) ss << " | " << g.temp_c << " C";
            if (g.has_power) ss << " | " << std::setprecision(0) << g.power_watts << " W";
            ss << "\n";
        }
        ss << "\nDisks (" << snap.disks.size() << "):\n";
        for (const auto& d : snap.disks) {
            ss << "  - [" << d.media_type << "] " << d.model << " (" << d.letters
               << ") | Active " << std::fixed << std::setprecision(1) << d.active_percent
               << "% | R " << FormatBytes(d.read_bytes_per_sec) << "/s | W "
               << FormatBytes(d.write_bytes_per_sec) << "/s | Used "
               << FormatBytes(d.used_bytes) << " / " << FormatBytes(d.total_bytes);
            if (d.has_temp) ss << " | " << d.temp_c << " C";
            ss << "\n";
        }
        ss << "\nNetwork (" << snap.net_adapters.size() << "):\n";
        for (const auto& n : snap.net_adapters) {
            ss << "  - [" << n.media << "] " << n.name << " (" << n.description << ") | RX "
               << FormatBytes(n.rx_bytes_per_sec) << "/s | TX "
               << FormatBytes(n.tx_bytes_per_sec) << "/s\n";
        }
        out.write(ss.str());
        return 0;
    }

    if (cmd == "ps" || cmd == "top") {
        size_t top_n = 25;
        std::string filter;
        std::string sort_by = "cpu";
        bool fast_mode = false;

        for (size_t i = 1; i < args.size(); ++i) {
            std::string a = ToLowerAscii(WideToUtf8(args[i]));
            if (a == "--top" && i + 1 < args.size()) {
                top_n = static_cast<size_t>(std::max<long>(1, std::wcstol(args[++i].c_str(), nullptr, 10)));
            } else if (a == "--filter" && i + 1 < args.size()) {
                filter = WideToUtf8(args[++i]);
            } else if (a == "--sort" && i + 1 < args.size()) {
                sort_by = ToLowerAscii(WideToUtf8(args[++i]));
            } else if (a == "--fast") {
                fast_mode = true;
            }
        }

        ProcessScanner scanner;
        auto snap = scanner.capture_snapshot();
        if (!fast_mode) {
            Sleep(180);
            snap = scanner.capture_snapshot();
        }

        JsonValue j = ProcessScanner::snapshot_to_json(snap, top_n, filter, sort_by);
        if (as_json) {
            out.writeln(j.dump());
            return 0;
        }

        std::ostringstream ss;
        ss << "CPU: " << std::fixed << std::setprecision(1) << snap.total_cpu_percent
           << "%  |  RAM: " << FormatBytes(snap.used_ram_bytes) << " / "
           << FormatBytes(snap.total_ram_bytes) << " (" << snap.ram_percent << "%)"
           << "  |  Processes: " << snap.process_count;
        if (snap.hung_count > 0) ss << "  |  HUNG: " << snap.hung_count;
        ss << "\n\n";
        ss << std::left << std::setw(8) << "PID" << std::setw(28) << "PROCESS"
           << std::right << std::setw(8) << "CPU %" << std::setw(13) << "PRIVATE RAM"
           << std::setw(10) << "THREADS" << "  STATUS\n";
        ss << std::string(78, '-') << "\n";

        if (const auto* arr = j.find("processes"); arr && arr->is_array()) {
            for (const auto& item : arr->as_array()) {
                std::string name = item.get_string("name");
                if (name.size() > 26) name = name.substr(0, 25) + "~";
                ss << std::left << std::setw(8) << item.get_int("pid")
                   << std::setw(28) << name
                   << std::right << std::setw(7) << std::fixed << std::setprecision(1)
                   << item.find("cpu_percent")->as_double() << "%"
                   << std::setw(13) << FormatBytes(static_cast<uint64_t>(item.get_int("private_bytes")))
                   << std::setw(10) << item.get_int("threads")
                   << "  " << (item.get_bool("is_hung") ? "FROZEN" : "OK") << "\n";
            }
        }
        out.write(ss.str());
        return 0;
    }

    if (cmd == "port" || cmd == "ports") {
        uint16_t filter_port = 0;
        bool listening_only = false;
        for (size_t i = 1; i < args.size(); ++i) {
            std::string a = ToLowerAscii(WideToUtf8(args[i]));
            if (a == "--listen" || a == "-l") {
                listening_only = true;
            } else if (a == "--json") {
                continue;
            } else {
                long p = std::wcstol(args[i].c_str(), nullptr, 10);
                if (p > 0 && p <= 65535) filter_port = static_cast<uint16_t>(p);
            }
        }

        auto entries = PortScanner::scan(filter_port, listening_only);
        if (as_json) {
            out.writeln(PortScanner::to_json(entries).dump());
            return 0;
        }

        if (entries.empty()) {
            out.writeln("No matching ports found.");
            return 0;
        }

        std::ostringstream ss;
        ss << std::left << std::setw(7) << "PROTO" << std::setw(24) << "LOCAL"
           << std::setw(14) << "STATE" << std::setw(8) << "PID" << "PROCESS\n";
        ss << std::string(78, '-') << "\n";
        for (const auto& e : entries) {
            std::string loc = e.local_addr + ":" + std::to_string(e.local_port);
            if (loc.size() > 22) loc = loc.substr(0, 21) + "~";
            ss << std::left << std::setw(7) << e.protocol << std::setw(24) << loc
               << std::setw(14) << e.state << std::setw(8) << e.pid << e.process_name << "\n";
        }
        out.write(ss.str());
        return 0;
    }

    if (cmd == "lock" || cmd == "locks" || cmd == "who") {
        std::wstring target;
        for (size_t i = 1; i < args.size(); ++i) {
            std::string a = ToLowerAscii(WideToUtf8(args[i]));
            if (a == "--json") continue;
            if (target.empty()) target = args[i];
        }
        if (target.empty()) {
            if (as_json) {
                JsonValue err = JsonValue::make_object();
                err.set("ok", false);
                err.set("error", "Missing file or folder path argument.");
                out.writeln(err.dump());
            } else {
                out.writeln("Usage: procray lock <FILE_OR_FOLDER> [--json]");
            }
            return 2;
        }

        auto res = LockScanner::scan(target);
        if (as_json) {
            out.writeln(LockScanner::to_json(res).dump());
            return res.ok ? 0 : 1;
        }
        if (!res.ok) {
            out.writeln("Error: " + res.error);
            return 1;
        }
        if (res.holders.empty()) {
            out.writeln("No active locks found on: " + res.target_path);
            return 0;
        }

        std::ostringstream ss;
        ss << "Found " << res.holders.size() << " locking process(es) on " << res.target_path << ":\n\n";
        for (const auto& h : res.holders) {
            ss << "  PID " << h.pid << "  [" << h.app_type << "]  " << h.process_name;
            if (!h.exe_path.empty()) ss << "  (" << h.exe_path << ")";
            ss << "\n";
        }
        out.write(ss.str());
        return 0;
    }

    if (cmd == "inspect") {
        DWORD pid = 0;
        for (size_t i = 1; i < args.size(); ++i) {
            std::string a = ToLowerAscii(WideToUtf8(args[i]));
            if (a == "--json") continue;
            pid = static_cast<DWORD>(std::wcstoul(args[i].c_str(), nullptr, 10));
            break;
        }
        if (pid == 0) {
            if (as_json) {
                JsonValue err = JsonValue::make_object();
                err.set("found", false);
                err.set("error", "Missing or invalid PID.");
                out.writeln(err.dump());
            } else {
                out.writeln("Usage: procray inspect <PID> [--json]");
            }
            return 2;
        }

        ProcessScanner scanner;
        auto details = scanner.inspect_process(pid);
        auto ports = PortScanner::scan(0, false, pid);
        JsonValue j = ProcessScanner::details_to_json(details);
        j.set("ports", PortScanner::to_json(ports).find("ports") ? *PortScanner::to_json(ports).find("ports") : JsonValue::make_array());

        if (as_json) {
            out.writeln(j.dump());
            return details.found ? 0 : 1;
        }
        if (!details.found) {
            out.writeln("Process PID " + std::to_string(pid) + " not found.");
            return 1;
        }

        std::ostringstream ss;
        ss << details.base.name << " (PID " << details.base.pid << ", PPID " << details.base.parent_pid << ")\n";
        ss << "  Path:        " << (details.base.exe_path.empty() ? "<protected>" : details.base.exe_path) << "\n";
        ss << "  Status:      " << (details.base.is_hung ? "FROZEN (Not Responding)" : "Healthy") << "\n";
        ss << "  Private RAM: " << FormatBytes(details.base.private_bytes)
           << "  |  Working Set: " << FormatBytes(details.base.working_set_bytes) << "\n";
        ss << "  Disk I/O:    Read " << FormatBytes(details.io_read_bytes)
           << "  |  Write " << FormatBytes(details.io_write_bytes) << "\n";
        ss << "  Open Ports:  " << ports.size() << "\n";
        ss << "  DLL Modules: " << details.modules.size()
           << (details.modules_access_denied ? " (access denied)" : "") << "\n";
        out.write(ss.str());
        return 0;
    }

    if (cmd == "update") {
        auto res = CheckForUpdate(kProcRayVersion);
        if (as_json) {
            out.writeln(UpdateCheckToJson(res).dump());
            return res.ok ? 0 : 1;
        }
        if (!res.ok) {
            out.writeln("Update check failed: " + res.error);
            return 1;
        }
        if (res.update_available) {
            out.writeln("Update available: v" + res.current_version + " -> v" + res.latest_version +
                        "\nRelease: " + res.release_url);
        } else {
            out.writeln("ProcRay v" + res.current_version + " is up to date (latest: v" +
                        res.latest_version + ").");
        }
        return 0;
    }

    if (cmd == "kill") {
        DWORD pid = 0;
        for (size_t i = 1; i < args.size(); ++i) {
            std::string a = ToLowerAscii(WideToUtf8(args[i]));
            if (a == "--json") continue;
            pid = static_cast<DWORD>(std::wcstoul(args[i].c_str(), nullptr, 10));
            break;
        }
        ProcessScanner scanner;
        auto res = scanner.terminate_process(pid);
        if (as_json) {
            out.writeln(ProcessScanner::kill_result_to_json(res).dump());
        } else {
            out.writeln((res.ok ? "OK: " : "Blocked/Error: ") + res.message);
        }
        return res.ok ? 0 : 1;
    }

    out.writeln("Unknown command: " + cmd + ". Run `procray --help` for usage.");
    return 2;
}

} // namespace procray
