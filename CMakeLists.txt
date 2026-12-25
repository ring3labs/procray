cmake_minimum_required(VERSION 3.22)
project(ProcRay VERSION 1.5.0 LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "ProcRay targets Windows 10/11 (Win32 API + WebView2).")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(WEBVIEW2_DIR "${CMAKE_SOURCE_DIR}/build/deps/webview2/build/native" CACHE PATH "Path to Microsoft.Web.WebView2 native SDK")
if(NOT EXISTS "${WEBVIEW2_DIR}/include/WebView2.h")
    message(FATAL_ERROR "WebView2 SDK not found at ${WEBVIEW2_DIR}. Run .\\build.ps1 once to auto-fetch it from NuGet, or pass -DWEBVIEW2_DIR=...")
endif()

add_executable(procray WIN32
    src/main.cpp
    src/core/process_scanner.cpp
    src/core/port_scanner.cpp
    src/core/lock_scanner.cpp
    src/core/icon_cache.cpp
    src/core/hardware_monitor.cpp
    src/core/settings.cpp
    src/core/updater.cpp
    src/cli/cli_runner.cpp
    src/cli/mcp_server.cpp
    src/gui/tray_icon_renderer.cpp
    src/gui/main_window.cpp
    src/procray.rc
)

target_include_directories(procray PRIVATE
    "${CMAKE_SOURCE_DIR}/src"
    "${WEBVIEW2_DIR}/include"
)

target_compile_definitions(procray PRIVATE
    UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX
)

target_compile_options(procray PRIVATE /W4 /utf-8 /EHsc)
target_link_options(procray PRIVATE /NODEFAULTLIB:MSVCRT)

target_link_libraries(procray PRIVATE
    "${WEBVIEW2_DIR}/x64/WebView2LoaderStatic.lib"
    user32 gdi32 shell32 ole32 oleaut32 uuid shlwapi advapi32
    dwmapi iphlpapi ws2_32 rstrtmgr psapi version windowscodecs winhttp bcrypt dxgi pdh powrprof wbemuuid
)
