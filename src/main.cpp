#include "core/win_utils.hpp"
#include "cli/cli_runner.hpp"
#include "cli/mcp_server.hpp"
#include "gui/main_window.hpp"

#include <shellapi.h>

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

    if (first == "--capture-preview" && args.size() >= 2) {
        procray::GuiLaunchOptions opts{};
        opts.capture_preview_path = args[1];
        return procray::RunGuiApp(hInstance, opts);
    }

    return procray::RunCliCommand(args);
}
