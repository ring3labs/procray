#pragma once

#include "core/win_utils.hpp"

#include <string>

namespace procray {

struct GuiLaunchOptions {
    std::wstring capture_preview_path;
};

int RunGuiApp(HINSTANCE hinstance, const GuiLaunchOptions& options);

} // namespace procray
