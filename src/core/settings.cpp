#include "core/settings.hpp"

#include <shlobj.h>
#include <shlwapi.h>

#include <algorithm>
#include <array>
#include <vector>

namespace procray {

namespace {

constexpr wchar_t kRunRegPath[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kStartupApprovedPath[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Explorer\\StartupApproved\\Run";
constexpr wchar_t kPersonalizePath[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";
constexpr wchar_t kAutostartValueName[] = L"ProcRay";

bool IsOneOf(std::string_view val, std::initializer_list<std::string_view> allowed) {
    for (auto item : allowed) {
        if (val == item) return true;
    }
    return false;
}

bool ReadFileUtf8(const std::wstring& path, std::string& out) {
    UniqueHandle h(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!h) return false;

    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h.get(), &sz) || sz.QuadPart <= 0 || sz.QuadPart > 1024 * 1024) {
        return false;
    }

    out.assign(static_cast<size_t>(sz.QuadPart), '\0');
    DWORD total = 0;
    while (total < static_cast<DWORD>(out.size())) {
        DWORD chunk = 0;
        if (!ReadFile(h.get(), out.data() + total,
                      static_cast<DWORD>(out.size()) - total, &chunk, nullptr) ||
            chunk == 0) {
            return false;
        }
        total += chunk;
    }
    return true;
}

bool WriteFileAtomicUtf8(const std::wstring& path, std::string_view data) {
    const std::wstring tmp_path = path + L".tmp";
    {
        UniqueHandle h(CreateFileW(tmp_path.c_str(), GENERIC_WRITE, 0, nullptr,
                                   CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
        if (!h) return false;

        const char* p = data.data();
        size_t rem = data.size();
        while (rem > 0) {
            DWORD chunk = static_cast<DWORD>(std::min<size_t>(rem, 65536));
            DWORD written = 0;
            if (!WriteFile(h.get(), p, chunk, &written, nullptr) || written == 0) {
                DeleteFileW(tmp_path.c_str());
                return false;
            }
            p += written;
            rem -= written;
        }
        FlushFileBuffers(h.get());
    }

    if (!MoveFileExW(tmp_path.c_str(), path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(tmp_path.c_str());
        return false;
    }
    return true;
}

std::string FormatPrettySettingsJson(const JsonValue& obj) {
    if (!obj.is_object()) return obj.dump();
    std::string out;
    out.reserve(1024);
    out += "{\n";
    const auto& pairs = obj.as_object();
    for (size_t i = 0; i < pairs.size(); ++i) {
        out += "  ";
        JsonValue::append_escaped(out, pairs[i].first);
        out += ": ";
        pairs[i].second.dump_to(out);
        if (i + 1 < pairs.size()) out.push_back(',');
        out.push_back('\n');
    }
    out += "}\n";
    return out;
}

std::wstring BuildAutostartCommand(bool start_minimized) {
    std::wstring exe = GetSelfExePath();
    if (exe.empty()) return {};
    std::wstring cmd = L"\"" + exe + L"\"";
    if (start_minimized) {
        cmd += L" --tray";
    }
    return cmd;
}

} // namespace

std::wstring GetAppDataDir() {
    wchar_t buf[MAX_PATH]{};
    DWORD len = GetEnvironmentVariableW(L"LOCALAPPDATA", buf, _countof(buf));
    std::wstring base;
    if (len > 0 && len < _countof(buf)) {
        base.assign(buf, len);
    } else {
        DWORD tlen = GetTempPathW(_countof(buf), buf);
        base.assign(buf, tlen);
    }
    if (!base.empty() && base.back() != L'\\') base.push_back(L'\\');
    std::wstring dir = base + L"ProcRay";
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    return dir;
}

std::wstring GetSettingsFilePath() {
    return GetAppDataDir() + L"\\settings.json";
}

bool IsSystemLightTheme() {
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kPersonalizePath, 0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD val = 0;
    DWORD type = 0;
    DWORD size = sizeof(val);
    LSTATUS st = RegQueryValueExW(hkey, L"AppsUseLightTheme", nullptr, &type,
                                  reinterpret_cast<LPBYTE>(&val), &size);
    RegCloseKey(hkey);
    if (st == ERROR_SUCCESS && type == REG_DWORD) {
        return val != 0;
    }
    return false;
}

std::string ResolveEffectiveTheme(const std::string& theme_mode) {
    if (theme_mode == "light") return "light";
    if (theme_mode == "dark") return "dark";
    return IsSystemLightTheme() ? "light" : "dark";
}

std::string DetectSystemLanguage() {
    LANGID lid = GetUserDefaultUILanguage();
    WORD primary = PRIMARYLANGID(lid);
    switch (primary) {
        case LANG_RUSSIAN:   return "ru";
        case LANG_UKRAINIAN: return "uk";
        case LANG_GERMAN:    return "de";
        case LANG_SPANISH:   return "es";
        case LANG_CHINESE:   return "zh";
        default:             return "en";
    }
}

std::string ResolveEffectiveLanguage(const std::string& lang_mode) {
    if (IsOneOf(lang_mode, {"en", "ru", "uk", "de", "es", "zh"})) {
        return lang_mode;
    }
    return DetectSystemLanguage();
}

AutostartStatus QueryAutostartStatus() {
    AutostartStatus status{};
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kRunRegPath, 0, KEY_QUERY_VALUE, &hkey) == ERROR_SUCCESS) {
        DWORD type = 0;
        DWORD bytes = 0;
        if (RegQueryValueExW(hkey, kAutostartValueName, nullptr, &type, nullptr, &bytes) == ERROR_SUCCESS &&
            (type == REG_SZ || type == REG_EXPAND_SZ) && bytes >= sizeof(wchar_t)) {
            std::wstring buf(bytes / sizeof(wchar_t), L'\0');
            if (RegQueryValueExW(hkey, kAutostartValueName, nullptr, &type,
                                 reinterpret_cast<LPBYTE>(buf.data()), &bytes) == ERROR_SUCCESS) {
                while (!buf.empty() && buf.back() == L'\0') buf.pop_back();
                if (!buf.empty()) {
                    status.enabled = true;
                    status.command = std::move(buf);
                }
            }
        }
        RegCloseKey(hkey);
    }

    if (status.enabled) {
        HKEY app_key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kStartupApprovedPath, 0, KEY_QUERY_VALUE, &app_key) ==
            ERROR_SUCCESS) {
            BYTE data[16]{};
            DWORD type = 0;
            DWORD size = sizeof(data);
            if (RegQueryValueExW(app_key, kAutostartValueName, nullptr, &type, data, &size) ==
                    ERROR_SUCCESS &&
                type == REG_BINARY && size >= 1) {
                // Windows encodes Task Manager disabled entries with an odd leading byte (e.g. 0x03)
                if ((data[0] & 0x01) != 0) {
                    status.disabled_by_windows = true;
                }
            }
            RegCloseKey(app_key);
        }
    }

    return status;
}

bool ApplyAutostartRegistry(bool enabled, bool start_minimized, std::string& error_out) {
    error_out.clear();
    if (enabled) {
        std::wstring cmd = BuildAutostartCommand(start_minimized);
        if (cmd.empty()) {
            error_out = "Unable to resolve procray.exe path.";
            return false;
        }
        HKEY hkey = nullptr;
        LSTATUS st = RegCreateKeyExW(HKEY_CURRENT_USER, kRunRegPath, 0, nullptr, 0,
                                     KEY_SET_VALUE, nullptr, &hkey, nullptr);
        if (st != ERROR_SUCCESS || !hkey) {
            error_out = "Failed to open Windows Run registry key (code " + std::to_string(st) + ").";
            return false;
        }
        DWORD bytes = static_cast<DWORD>((cmd.size() + 1) * sizeof(wchar_t));
        st = RegSetValueExW(hkey, kAutostartValueName, 0, REG_SZ,
                            reinterpret_cast<const BYTE*>(cmd.c_str()), bytes);
        RegCloseKey(hkey);
        if (st != ERROR_SUCCESS) {
            error_out = "Failed to write Windows Run registry value (code " + std::to_string(st) + ").";
            return false;
        }

        // Clear any Task Manager disabled override so Windows actually launches ProcRay
        HKEY app_key = nullptr;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, kStartupApprovedPath, 0, KEY_SET_VALUE, &app_key) ==
            ERROR_SUCCESS) {
            RegDeleteValueW(app_key, kAutostartValueName);
            RegCloseKey(app_key);
        }
        return true;
    }

    HKEY hkey = nullptr;
    LSTATUS st = RegOpenKeyExW(HKEY_CURRENT_USER, kRunRegPath, 0, KEY_SET_VALUE, &hkey);
    if (st == ERROR_FILE_NOT_FOUND) {
        return true;
    }
    if (st != ERROR_SUCCESS || !hkey) {
        error_out = "Failed to open Windows Run registry key (code " + std::to_string(st) + ").";
        return false;
    }
    st = RegDeleteValueW(hkey, kAutostartValueName);
    RegCloseKey(hkey);
    if (st != ERROR_SUCCESS && st != ERROR_FILE_NOT_FOUND) {
        error_out = "Failed to remove Windows Run registry value (code " + std::to_string(st) + ").";
        return false;
    }
    return true;
}

AppSettings DefaultSettings() {
    return AppSettings{};
}

void SanitizeSettings(AppSettings& s) {
    if (!IsOneOf(s.theme, {"auto", "dark", "light"})) {
        s.theme = "auto";
    }
    if (!IsOneOf(s.language, {"auto", "en", "ru", "uk", "de", "es", "zh"})) {
        s.language = "auto";
    }
    if (s.poll_ms != 0 && s.poll_ms != 1000 && s.poll_ms != 2000 && s.poll_ms != 5000) {
        s.poll_ms = 2000;
    }
    if (s.max_processes != 80 && s.max_processes != 160 &&
        s.max_processes != 300 && s.max_processes != 500) {
        s.max_processes = 160;
    }
    if (!IsOneOf(s.default_tab, {"processes", "hardware", "locks", "ports", "mcp"})) {
        s.default_tab = "processes";
    }
    if (!IsOneOf(s.default_sort, {"cpu", "ram", "io", "pid", "name"})) {
        s.default_sort = "cpu";
    }
    if (!IsOneOf(s.tray_icon_mode, {"logo", "cpu_bar", "cpu_pct", "ram_pct", "gpu_temp", "cpu_temp"})) {
        s.tray_icon_mode = "logo";
    }
    if (s.window_w < 900 || s.window_w > 7680) s.window_w = 1240;
    if (s.window_h < 580 || s.window_h > 4320) s.window_h = 800;
}

AppSettings LoadSettingsFromDisk(bool sync_registry) {
    AppSettings s = DefaultSettings();
    std::string raw;
    if (ReadFileUtf8(GetSettingsFilePath(), raw)) {
        JsonValue doc;
        std::string err;
        if (ParseJson(raw, doc, err) && doc.is_object()) {
            ApplyJsonPatchToSettings(s, doc);
        }
    }

    if (sync_registry) {
        AutostartStatus reg = QueryAutostartStatus();
        s.autostart = reg.enabled && !reg.disabled_by_windows;
    }

    SanitizeSettings(s);
    return s;
}

bool SaveSettingsToDisk(const AppSettings& s) {
    JsonValue obj = SettingsToJson(s, false);
    std::string text = FormatPrettySettingsJson(obj);
    return WriteFileAtomicUtf8(GetSettingsFilePath(), text);
}

JsonValue SettingsToJson(const AppSettings& s, bool include_runtime_meta) {
    JsonValue j = JsonValue::make_object();
    j.set("autostart", s.autostart);
    j.set("start_minimized", s.start_minimized);
    j.set("close_to_tray", s.close_to_tray);
    j.set("minimize_to_tray", s.minimize_to_tray);
    j.set("show_tray_icon", s.show_tray_icon);
    j.set("tray_icon_mode", s.tray_icon_mode);
    j.set("tray_live_tooltip", s.tray_live_tooltip);
    j.set("always_on_top", s.always_on_top);
    j.set("remember_window_bounds", s.remember_window_bounds);

    j.set("theme", s.theme);
    j.set("language", s.language);
    j.set("compact_rows", s.compact_rows);
    j.set("show_process_icons", s.show_process_icons);

    j.set("poll_ms", s.poll_ms);
    j.set("pause_when_minimized", s.pause_when_minimized);
    j.set("max_processes", s.max_processes);
    j.set("default_tab", s.default_tab);
    j.set("default_sort", s.default_sort);

    j.set("kpi_cpu", s.kpi_cpu);
    j.set("kpi_cpu_temp", s.kpi_cpu_temp);
    j.set("kpi_ram", s.kpi_ram);
    j.set("kpi_gpu", s.kpi_gpu);
    j.set("kpi_gpu_temp", s.kpi_gpu_temp);
    j.set("kpi_disk", s.kpi_disk);
    j.set("kpi_disk_temp", s.kpi_disk_temp);
    j.set("kpi_net", s.kpi_net);
    j.set("kpi_procs", s.kpi_procs);
    j.set("kpi_ports", s.kpi_ports);
    j.set("kpi_battery", s.kpi_battery);
    j.set("hw_gpu", s.hw_gpu);
    j.set("hw_disks", s.hw_disks);
    j.set("hw_network", s.hw_network);
    j.set("hw_sensors", s.hw_sensors);

    j.set("confirm_kill", s.confirm_kill);
    j.set("privacy_mode", s.privacy_mode);

    j.set("auto_check_updates", s.auto_check_updates);
    j.set("auto_download_updates", s.auto_download_updates);
    j.set("notify_updates", s.notify_updates);

    j.set("has_window_bounds", s.has_window_bounds);
    j.set("window_x", s.window_x);
    j.set("window_y", s.window_y);
    j.set("window_w", s.window_w);
    j.set("window_h", s.window_h);
    j.set("window_maximized", s.window_maximized);

    if (include_runtime_meta) {
        const std::string resolved_theme = ResolveEffectiveTheme(s.theme);
        const std::string resolved_lang = ResolveEffectiveLanguage(s.language);
        const AutostartStatus reg = QueryAutostartStatus();
        j.set("effective_theme", resolved_theme);
        j.set("system_theme", IsSystemLightTheme() ? "light" : "dark");
        j.set("effective_language", resolved_lang);
        j.set("system_language", DetectSystemLanguage());
        j.set("autostart_disabled_by_windows", reg.disabled_by_windows);
        j.set("settings_path", WideToUtf8(GetSettingsFilePath()));
    }
    return j;
}

bool ApplyJsonPatchToSettings(AppSettings& s, const JsonValue& patch) {
    if (!patch.is_object()) return false;
    bool changed = false;

    auto read_bool = [&](const char* key, bool& field) {
        if (const auto* v = patch.find(key); v && v->is_bool()) {
            if (field != v->as_bool()) {
                field = v->as_bool();
                changed = true;
            }
        }
    };
    auto read_int = [&](const char* key, int& field) {
        if (const auto* v = patch.find(key); v && v->is_number()) {
            int nv = static_cast<int>(v->as_int());
            if (field != nv) {
                field = nv;
                changed = true;
            }
        }
    };
    auto read_str = [&](const char* key, std::string& field) {
        if (const auto* v = patch.find(key); v && v->is_string()) {
            if (field != v->as_string()) {
                field = v->as_string();
                changed = true;
            }
        }
    };

    read_bool("autostart", s.autostart);
    read_bool("start_minimized", s.start_minimized);
    read_bool("close_to_tray", s.close_to_tray);
    read_bool("minimize_to_tray", s.minimize_to_tray);
    read_bool("show_tray_icon", s.show_tray_icon);
    read_str("tray_icon_mode", s.tray_icon_mode);
    read_bool("tray_live_tooltip", s.tray_live_tooltip);
    read_bool("always_on_top", s.always_on_top);
    read_bool("remember_window_bounds", s.remember_window_bounds);

    read_str("theme", s.theme);
    read_str("language", s.language);
    read_bool("compact_rows", s.compact_rows);
    read_bool("show_process_icons", s.show_process_icons);

    read_int("poll_ms", s.poll_ms);
    read_bool("pause_when_minimized", s.pause_when_minimized);
    read_int("max_processes", s.max_processes);
    read_str("default_tab", s.default_tab);
    read_str("default_sort", s.default_sort);

    read_bool("kpi_cpu", s.kpi_cpu);
    read_bool("kpi_cpu_temp", s.kpi_cpu_temp);
    read_bool("kpi_ram", s.kpi_ram);
    read_bool("kpi_gpu", s.kpi_gpu);
    read_bool("kpi_gpu_temp", s.kpi_gpu_temp);
    read_bool("kpi_disk", s.kpi_disk);
    read_bool("kpi_disk_temp", s.kpi_disk_temp);
    read_bool("kpi_net", s.kpi_net);
    read_bool("kpi_procs", s.kpi_procs);
    read_bool("kpi_ports", s.kpi_ports);
    read_bool("kpi_battery", s.kpi_battery);
    read_bool("hw_gpu", s.hw_gpu);
    read_bool("hw_disks", s.hw_disks);
    read_bool("hw_network", s.hw_network);
    read_bool("hw_sensors", s.hw_sensors);

    read_bool("confirm_kill", s.confirm_kill);
    read_bool("privacy_mode", s.privacy_mode);

    read_bool("auto_check_updates", s.auto_check_updates);
    read_bool("auto_download_updates", s.auto_download_updates);
    read_bool("notify_updates", s.notify_updates);

    read_bool("has_window_bounds", s.has_window_bounds);
    read_int("window_x", s.window_x);
    read_int("window_y", s.window_y);
    read_int("window_w", s.window_w);
    read_int("window_h", s.window_h);
    read_bool("window_maximized", s.window_maximized);

    SanitizeSettings(s);
    return changed;
}

} // namespace procray
