#pragma once

#include "core/json.hpp"
#include "core/win_utils.hpp"

#include <string>

namespace procray {

struct AppSettings {
    // Startup & Window behavior
    bool autostart = false;
    bool start_minimized = false;
    bool close_to_tray = true;
    bool minimize_to_tray = false;
    bool show_tray_icon = true;
    std::string tray_icon_mode = "logo"; // "logo" | "cpu_bar" | "cpu_pct" | "ram_pct" | "gpu_temp" | "cpu_temp"
    bool tray_live_tooltip = true;
    bool always_on_top = false;
    bool remember_window_bounds = true;

    // Appearance & Language
    std::string theme = "auto";      // "auto" | "dark" | "light"
    std::string language = "auto";   // "auto" | "en" | "ru" | "uk" | "de" | "es" | "zh"
    bool compact_rows = false;
    bool show_process_icons = true;

    // Monitoring & Performance
    int poll_ms = 2000;              // 1000 | 2000 | 5000 | 0
    bool pause_when_minimized = true;
    int max_processes = 160;         // 80 | 160 | 300 | 500
    std::string default_tab = "processes"; // "processes" | "hardware" | "locks" | "ports" | "mcp"
    std::string default_sort = "cpu";      // "cpu" | "ram" | "io" | "pid" | "name"

    // Dashboard Widgets & Hardware Telemetry
    bool kpi_cpu = true;
    bool kpi_cpu_temp = false;
    bool kpi_ram = true;
    bool kpi_gpu = true;
    bool kpi_gpu_temp = false;
    bool kpi_disk = true;
    bool kpi_disk_temp = false;
    bool kpi_net = false;
    bool kpi_procs = true;
    bool kpi_ports = true;
    bool kpi_battery = false;
    bool hw_gpu = true;
    bool hw_disks = true;
    bool hw_network = true;
    bool hw_sensors = true;

    // Safety & Privacy
    bool confirm_kill = true;
    bool privacy_mode = false;

    // Updates
    bool auto_check_updates = true;
    bool auto_download_updates = false;
    bool notify_updates = true;

    // Persisted window placement
    bool has_window_bounds = false;
    int window_x = 0;
    int window_y = 0;
    int window_w = 1240;
    int window_h = 800;
    bool window_maximized = false;
};

struct AutostartStatus {
    bool enabled = false;
    bool disabled_by_windows = false; // Disabled via Windows Task Manager Startup tab
    std::wstring command;
};

std::wstring GetAppDataDir();
std::wstring GetSettingsFilePath();

bool IsSystemLightTheme();
std::string ResolveEffectiveTheme(const std::string& theme_mode);

std::string DetectSystemLanguage();
std::string ResolveEffectiveLanguage(const std::string& lang_mode);

AutostartStatus QueryAutostartStatus();
bool ApplyAutostartRegistry(bool enabled, bool start_minimized, std::string& error_out);

AppSettings DefaultSettings();
void SanitizeSettings(AppSettings& s);

AppSettings LoadSettingsFromDisk(bool sync_registry = true);
bool SaveSettingsToDisk(const AppSettings& s);

JsonValue SettingsToJson(const AppSettings& s, bool include_runtime_meta = true);
bool ApplyJsonPatchToSettings(AppSettings& s, const JsonValue& patch);

} // namespace procray
