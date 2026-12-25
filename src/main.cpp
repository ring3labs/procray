#include "core/updater.hpp"
#include "core/win_utils.hpp"
#include "cli/cli_runner.hpp"
#include "cli/mcp_server.hpp"
#include "gui/main_window.hpp"

#include <shellapi.h>

#include <cstdlib>
#include <string>
#include <vector>

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int) {
    int argc = 0;
    LPWSTR* argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::wstring> args;
    if (argv && argc > 1) {
        args.reserve(static_cast<size_t>(argc - 1));
        for (int i = 1; i < argc; ++i) {
            args.emplace_back(argv[i]);
        }
    }
    if (argv) {
        LocalFree(argv);
    }

    if (args.empty()) {
        procray::GuiLaunchOptions opts{};
        return procray::RunGuiApp(hInstance, opts);
    }

    const std::string first = procray::ToLowerAscii(procray::WideToUtf8(args[0]));
    if (first == "--mcp" || first == "mcp") {
        return procray::RunMcpServer();
    }

    if (first == "--apply-update" && args.size() >= 3) {
        DWORD parent_pid = static_cast<DWORD>(std::wcstoul(args[2].c_str(), nullptr, 10));
        bool in_tray = false;
        for (size_t i = 3; i < args.size(); ++i) {
            std::string flag = procray::ToLowerAscii(procray::WideToUtf8(args[i]));
            if (flag == "--tray" || flag == "--minimized") in_tray = true;
        }
        return procray::RunElevatedApplyUpdate(args[1], parent_pid, in_tray);
    }

    if (first == "--cleanup-old-exe" || first == "--tray" || first == "--minimized" ||
        first == "--capture-preview") {
        procray::GuiLaunchOptions opts{};
        for (size_t i = 0; i < args.size(); ++i) {
            const std::string flag = procray::ToLowerAscii(procray::WideToUtf8(args[i]));
            if (flag == "--cleanup-old-exe" && i + 1 < args.size()) {
                procray::CleanupOldExeFile(args[++i]);
            } else if (flag == "--tray" || flag == "--minimized") {
                opts.start_minimized = true;
            } else if (flag == "--capture-preview" && i + 1 < args.size()) {
                opts.capture_preview_path = args[++i];
            } else if (flag == "--tab" && i + 1 < args.size()) {
                opts.override_tab = procray::ToLowerAscii(procray::WideToUtf8(args[++i]));
            } else if (flag == "--theme" && i + 1 < args.size()) {
                opts.override_theme = procray::ToLowerAscii(procray::WideToUtf8(args[++i]));
            } else if (flag == "--lang" && i + 1 < args.size()) {
                opts.override_lang = procray::ToLowerAscii(procray::WideToUtf8(args[++i]));
            } else if (flag == "--preview-update") {
                opts.preview_update = true;
            }
        }
        return procray::RunGuiApp(hInstance, opts);
    }

    return procray::RunCliCommand(args);
}
