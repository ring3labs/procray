#pragma once

#include "core/win_utils.hpp"

#include <string>

namespace procray {

struct GuiLaunchOptions {
    std::wstring capture_preview_path;
    bool start_minimized = false;
    bool preview_update = false;
    std::string override_tab;
    std::string override_theme;
    std::string override_lang;
};

int RunGuiApp(HINSTANCE hinstance, const GuiLaunchOptions& options);

} // namespace procray
