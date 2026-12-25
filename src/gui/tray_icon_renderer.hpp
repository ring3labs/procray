#pragma once

#include "core/win_utils.hpp"

#include <string>

namespace procray {

struct TrayIconSample {
    int cpu_pct = 0;
    int ram_pct = 0;
    bool has_gpu_temp = false;
    int gpu_temp_c = 0;
    bool has_cpu_temp = false;
    int cpu_temp_c = 0;
    bool cpu_temp_acpi = false;
};

bool IsTaskbarLightTheme();

// Returns a unique cache key for the currently rendered icon state.
// Empty string means use the default static ProcRay logo icon.
std::string BuildTrayIconKey(const std::string& mode, const TrayIconSample& sample,
                             bool light_taskbar, int icon_size);

// Renders a crisp ARGB HICON for dynamic tray modes ("cpu_bar", "cpu_pct", "ram_pct", "gpu_temp", "cpu_temp").
// Caller owns the returned HICON and must call DestroyIcon() when done.
HICON RenderDynamicTrayIcon(const std::string& mode, const TrayIconSample& sample,
                            bool light_taskbar, int icon_size);

} // namespace procray
