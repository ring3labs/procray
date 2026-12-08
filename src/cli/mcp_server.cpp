#include "cli/mcp_server.hpp"
#include "cli/cli_runner.hpp"
#include "core/hardware_monitor.hpp"
#include "core/json.hpp"
#include "core/lock_scanner.hpp"
#include "core/port_scanner.hpp"
#include "core/process_scanner.hpp"
#include "core/win_utils.hpp"

#include <algorithm>
#include <cstdlib>
#include <string>
#include <vector>

namespace procray {

namespace {

class StdioTransport {
public:
    StdioTransport()
        : in_(GetStdHandle(STD_INPUT_HANDLE)),
          out_(GetStdHandle(STD_OUTPUT_HANDLE)) {}

    bool read_message(std::string& payload, bool& used_content_length) {
        used_content_length = false;
        std::string line;
        while (read_line(line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            if (line.empty()) continue;

            // Auto-detect Content-Length framing vs newline-delimited JSON
            if (line.rfind("Content-Length:", 0) == 0 || line.rfind("content-length:", 0) == 0) {
                size_t content_len = static_cast<size_t>(std::strtoull(line.c_str() + 15, nullptr, 10));
                std::string hdr;
                while (read_line(hdr)) {
                    if (!hdr.empty() && hdr.back() == '\r') hdr.pop_back();
                    if (hdr.empty()) break;
                }
                if (content_len == 0 || content_len > 16 * 1024 * 1024) return false;
                if (!read_exact(payload, content_len)) return false;
                used_content_length = true;
                return true;
            }

            payload = std::move(line);
            return true;
        }
        return false;
    }

    void write_message(const std::string& payload, bool use_content_length) {
        if (!out_ || out_ == INVALID_HANDLE_VALUE) return;
        std::string frame;
        if (use_content_length) {
            frame = "Content-Length: " + std::to_string(payload.size()) + "\r\n\r\n" + payload;
        } else {
            frame = payload + "\n";
        }
        const char* p = frame.data();
        size_t rem = frame.size();
        while (rem > 0) {
            DWORD chunk = static_cast<DWORD>(std::min<size_t>(rem, 65536));
            DWORD written = 0;
            if (!WriteFile(out_, p, chunk, &written, nullptr) || written == 0) break;
            p += written;
            rem -= written;
        }
    }

private:
    HANDLE in_ = nullptr;
    HANDLE out_ = nullptr;
    std::string buf_;
    size_t pos_ = 0;

    bool refill() {
        if (!in_ || in_ == INVALID_HANDLE_VALUE) return false;
        char tmp[4096];
        DWORD read_bytes = 0;
        if (!ReadFile(in_, tmp, sizeof(tmp), &read_bytes, nullptr) || read_bytes == 0) {
            return false;
        }
        if (pos_ > 0) {
            buf_.erase(0, pos_);
            pos_ = 0;
        }
        buf_.append(tmp, read_bytes);
        return true;
    }

    bool read_line(std::string& out) {
        out.clear();
        for (;;) {
            auto nl = buf_.find('\n', pos_);
            if (nl != std::string::npos) {
                out.assign(buf_.data() + pos_, nl - pos_);
                pos_ = nl + 1;
                return true;
            }
            if (!refill()) {
                if (pos_ < buf_.size()) {
                    out.assign(buf_.data() + pos_, buf_.size() - pos_);
                    pos_ = buf_.size();
                    return true;
                }
                return false;
            }
        }
    }

    bool read_exact(std::string& out, size_t n) {
        out.clear();
        out.reserve(n);
        while (out.size() < n) {
            size_t avail = buf_.size() - pos_;
            if (avail == 0) {
                if (!refill()) return false;
                avail = buf_.size() - pos_;
            }
            size_t take = std::min(avail, n - out.size());
            out.append(buf_.data() + pos_, take);
            pos_ += take;
        }
        return true;
    }
};

JsonValue MakeProp(const char* type, const char* desc) {
    JsonValue p = JsonValue::make_object();
    p.set("type", type);
    p.set("description", desc);
    return p;
}

JsonValue MakeToolDef(const char* name, const char* desc, JsonValue props,
                      std::vector<const char*> required = {}) {
    JsonValue schema = JsonValue::make_object();
    schema.set("type", "object");
    schema.set("properties", std::move(props));
    if (!required.empty()) {
        JsonValue req = JsonValue::make_array();
        for (const char* r : required) req.push_back(r);
        schema.set("required", std::move(req));
    }
    JsonValue tool = JsonValue::make_object();
    tool.set("name", name);
    tool.set("description", desc);
    tool.set("inputSchema", std::move(schema));
    return tool;
}

JsonValue BuildToolsList() {
    JsonValue tools = JsonValue::make_array();

    tools.push_back(MakeToolDef(
        "get_system_overview",
        "Get live Windows CPU %, RAM usage, hung GUI window alerts, and top 10 resource consumers.",
        JsonValue::make_object()));

    {
        JsonValue props = JsonValue::make_object();
        tools.push_back(MakeToolDef(
            "get_hardware_telemetry",
            "Live Windows hardware telemetry: GPUs (utilization, VRAM, temp/power), SSD/NVMe/HDD drives (active %, R/W B/s, space), active network adapters (RX/TX), CPU model/clock, and power/battery.",
            std::move(props)));
    }

    {
        JsonValue props = JsonValue::make_object();
        props.set("filter", MakeProp("string", "Optional substring filter by process name, path, or PID."));
        props.set("sort_by", MakeProp("string", "Sort order: 'cpu', 'ram', 'io', 'pid', or 'name'."));
        props.set("limit", MakeProp("integer", "Maximum processes to return (default 25, max 200)."));
        tools.push_back(MakeToolDef(
            "list_processes",
            "List running Windows processes with CPU %, Private RAM, Disk I/O, thread count, and hung-window flags.",
            std::move(props)));
    }

    {
        JsonValue props = JsonValue::make_object();
        props.set("port", MakeProp("integer", "Optional TCP/UDP port number to look up (e.g. 3000, 8080, 5432)."));
        props.set("listening_only", MakeProp("boolean", "If true, return only LISTEN TCP sockets and bound UDP ports."));
        tools.push_back(MakeToolDef(
            "find_port_owner",
            "Find which Windows processes own open TCP/UDP ports (IPv4 & IPv6).",
            std::move(props)));
    }

    {
        JsonValue props = JsonValue::make_object();
        props.set("path", MakeProp("string", "Absolute or relative path to a locked file or directory."));
        tools.push_back(MakeToolDef(
            "find_file_locks",
            "Identify Windows processes holding locks or loaded modules on a file or folder via Restart Manager.",
            std::move(props), {"path"}));
    }

    {
        JsonValue props = JsonValue::make_object();
        props.set("pid", MakeProp("integer", "Process ID to inspect."));
        tools.push_back(MakeToolDef(
            "inspect_process",
            "Deep X-ray of a single PID: full executable path, memory breakdown, Disk I/O, open ports, hung status, and loaded DLLs.",
            std::move(props), {"pid"}));
    }

    {
        JsonValue props = JsonValue::make_object();
        props.set("pid", MakeProp("integer", "Process ID to terminate safely."));
        tools.push_back(MakeToolDef(
            "kill_process",
            "Safely terminate a non-critical Windows process by PID (critical OS processes are blocked).",
            std::move(props), {"pid"}));
    }

    JsonValue result = JsonValue::make_object();
    result.set("tools", std::move(tools));
    return result;
}

JsonValue WrapToolResult(const JsonValue& data, bool is_error = false) {
    JsonValue item = JsonValue::make_object();
    item.set("type", "text");
    item.set("text", data.dump());
    JsonValue content = JsonValue::make_array();
    content.push_back(std::move(item));

    JsonValue res = JsonValue::make_object();
    res.set("content", std::move(content));
    res.set("isError", is_error);
    return res;
}

} // namespace

int RunMcpServer() {
    StdioTransport io;
    ProcessScanner scanner;
    HardwareMonitor hw_monitor;
    // Prime CPU & PDH hardware baselines once on startup
    scanner.capture_snapshot();
    hw_monitor.capture({});

    std::string payload;
    bool use_cl = false;
    while (io.read_message(payload, use_cl)) {
        JsonValue req;
        std::string parse_err;
        if (!ParseJson(payload, req, parse_err) || !req.is_object()) {
            JsonValue resp = JsonValue::make_object();
            resp.set("jsonrpc", "2.0");
            resp.set("id", nullptr);
            JsonValue err = JsonValue::make_object();
            err.set("code", -32700);
            err.set("message", "Parse error: " + parse_err);
            resp.set("error", std::move(err));
            io.write_message(resp.dump(), use_cl);
            continue;
        }

        const JsonValue* id_ptr = req.find("id");
        const std::string method = req.get_string("method");

        // JSON-RPC notifications have no "id" and must NOT receive a response
        if (!id_ptr) {
            continue;
        }

        JsonValue resp = JsonValue::make_object();
        resp.set("jsonrpc", "2.0");
        resp.set("id", *id_ptr);

        if (method == "initialize") {
            JsonValue result = JsonValue::make_object();
            result.set("protocolVersion", "2024-11-05");
            JsonValue caps = JsonValue::make_object();
            caps.set("tools", JsonValue::make_object());
            result.set("capabilities", std::move(caps));
            JsonValue info = JsonValue::make_object();
            info.set("name", "procray");
            info.set("version", kProcRayVersion);
            result.set("serverInfo", std::move(info));
            resp.set("result", std::move(result));
        } else if (method == "ping") {
            resp.set("result", JsonValue::make_object());
        } else if (method == "tools/list") {
            resp.set("result", BuildToolsList());
        } else if (method == "tools/call") {
            const JsonValue* params = req.find("params");
            const std::string tool_name = params ? params->get_string("name") : "";
            const JsonValue* args_ptr = params ? params->find("arguments") : nullptr;
            JsonValue empty_args = JsonValue::make_object();
            const JsonValue& args = (args_ptr && args_ptr->is_object()) ? *args_ptr : empty_args;

            if (tool_name == "get_system_overview") {
                auto snap = scanner.capture_snapshot();
                resp.set("result", WrapToolResult(ProcessScanner::snapshot_to_json(snap, 10, "", "cpu")));
            } else if (tool_name == "get_hardware_telemetry") {
                auto hw = hw_monitor.capture({});
                resp.set("result", WrapToolResult(HardwareMonitor::to_json(hw)));
            } else if (tool_name == "list_processes") {
                std::string filter = args.get_string("filter");
                std::string sort_by = args.get_string("sort_by", "cpu");
                int64_t limit = std::clamp<int64_t>(args.get_int("limit", 25), 1, 200);
                auto snap = scanner.capture_snapshot();
                resp.set("result", WrapToolResult(ProcessScanner::snapshot_to_json(
                                       snap, static_cast<size_t>(limit), filter, sort_by)));
            } else if (tool_name == "find_port_owner") {
                int64_t port_num = args.get_int("port", 0);
                uint16_t port = (port_num > 0 && port_num <= 65535) ? static_cast<uint16_t>(port_num) : 0;
                bool listening = args.get_bool("listening_only", false);
                auto entries = PortScanner::scan(port, listening);
                resp.set("result", WrapToolResult(PortScanner::to_json(entries)));
            } else if (tool_name == "find_file_locks") {
                std::string path = args.get_string("path");
                if (path.empty()) {
                    JsonValue err = JsonValue::make_object();
                    err.set("ok", false);
                    err.set("error", "Argument 'path' is required.");
                    resp.set("result", WrapToolResult(err, true));
                } else {
                    auto res = LockScanner::scan(Utf8ToWide(path));
                    resp.set("result", WrapToolResult(LockScanner::to_json(res), !res.ok));
                }
            } else if (tool_name == "inspect_process") {
                int64_t pid = args.get_int("pid", 0);
                if (pid <= 0) {
                    JsonValue err = JsonValue::make_object();
                    err.set("found", false);
                    err.set("error", "Valid positive integer 'pid' is required.");
                    resp.set("result", WrapToolResult(err, true));
                } else {
                    auto d = scanner.inspect_process(static_cast<DWORD>(pid));
                    auto ports = PortScanner::scan(0, false, static_cast<DWORD>(pid));
                    JsonValue j = ProcessScanner::details_to_json(d);
                    JsonValue pj = PortScanner::to_json(ports);
                    if (const auto* parr = pj.find("ports")) j.set("ports", *parr);
                    resp.set("result", WrapToolResult(j, !d.found));
                }
            } else if (tool_name == "kill_process") {
                int64_t pid = args.get_int("pid", 0);
                auto r = scanner.terminate_process(static_cast<DWORD>(std::max<int64_t>(0, pid)));
                resp.set("result", WrapToolResult(ProcessScanner::kill_result_to_json(r), !r.ok));
            } else {
                JsonValue err = JsonValue::make_object();
                err.set("code", -32602);
                err.set("message", "Unknown tool: " + tool_name);
                resp.set("error", std::move(err));
            }
        } else {
            JsonValue err = JsonValue::make_object();
            err.set("code", -32601);
            err.set("message", "Method not found: " + method);
            resp.set("error", std::move(err));
        }

        io.write_message(resp.dump(), use_cl);
    }

    return 0;
}

} // namespace procray
