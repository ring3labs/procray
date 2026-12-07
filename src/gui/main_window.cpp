#include "gui/main_window.hpp"
#include "cli/cli_runner.hpp"
#include "core/icon_cache.hpp"
#include "core/json.hpp"
#include "core/lock_scanner.hpp"
#include "core/port_scanner.hpp"
#include "core/process_scanner.hpp"
#include "gui/ui_bundle.hpp"
#include "resource.h"

#include <dwmapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <WebView2.h>

#include <atomic>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <queue>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace procray {

namespace {

constexpr UINT WM_APP_IPC_FLUSH = WM_APP + 1;
constexpr UINT WM_APP_TRAY = WM_APP + 2;
constexpr UINT WM_APP_SHOW_WINDOW = WM_APP + 3;
constexpr UINT_PTR IDT_CAPTURE_PREVIEW = 9001;
constexpr DWORD kDwmUseImmersiveDarkMode = 20;

constexpr UINT IDM_TRAY_OPEN = 40001;
constexpr UINT IDM_TRAY_LOCKS = 40002;
constexpr UINT IDM_TRAY_PORTS = 40003;
constexpr UINT IDM_TRAY_QUIT = 40004;

template <typename Interface>
class ComBase : public Interface {
public:
    virtual ~ComBase() = default;

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override {
        if (!ppv) return E_POINTER;
        if (riid == __uuidof(IUnknown) || riid == __uuidof(Interface)) {
            *ppv = static_cast<Interface*>(this);
            AddRef();
            return S_OK;
        }
        *ppv = nullptr;
        return E_NOINTERFACE;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs_; }
    ULONG STDMETHODCALLTYPE Release() override {
        ULONG c = --refs_;
        if (c == 0) delete this;
        return c;
    }

private:
    std::atomic<ULONG> refs_{1};
};

class EnvCompletedHandler final
    : public ComBase<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler> {
public:
    using Fn = std::function<void(HRESULT, ICoreWebView2Environment*)>;
    explicit EnvCompletedHandler(Fn fn) : fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr, ICoreWebView2Environment* env) override {
        if (fn_) fn_(hr, env);
        return S_OK;
    }

private:
    Fn fn_;
};

class ControllerCompletedHandler final
    : public ComBase<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler> {
public:
    using Fn = std::function<void(HRESULT, ICoreWebView2Controller*)>;
    explicit ControllerCompletedHandler(Fn fn) : fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr, ICoreWebView2Controller* ctrl) override {
        if (fn_) fn_(hr, ctrl);
        return S_OK;
    }

private:
    Fn fn_;
};

class WebMessageHandler final : public ComBase<ICoreWebView2WebMessageReceivedEventHandler> {
public:
    using Fn = std::function<void(ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs*)>;
    explicit WebMessageHandler(Fn fn) : fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender,
                                     ICoreWebView2WebMessageReceivedEventArgs* args) override {
        if (fn_) fn_(sender, args);
        return S_OK;
    }

private:
    Fn fn_;
};

class NavCompletedHandler final : public ComBase<ICoreWebView2NavigationCompletedEventHandler> {
public:
    using Fn = std::function<void(ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs*)>;
    explicit NavCompletedHandler(Fn fn) : fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender,
                                     ICoreWebView2NavigationCompletedEventArgs* args) override {
        if (fn_) fn_(sender, args);
        return S_OK;
    }

private:
    Fn fn_;
};

class CaptureCompletedHandler final : public ComBase<ICoreWebView2CapturePreviewCompletedHandler> {
public:
    using Fn = std::function<void(HRESULT)>;
    explicit CaptureCompletedHandler(Fn fn) : fn_(std::move(fn)) {}
    HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr) override {
        if (fn_) fn_(hr);
        return S_OK;
    }

private:
    Fn fn_;
};

std::wstring GetWebViewDataDir() {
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
    std::wstring dir = base + L"ProcRay\\WebView2";
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    return dir;
}

std::wstring ShowNativePicker(HWND owner, bool pick_folder) {
    IFileOpenDialog* dlg = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&dlg));
    if (FAILED(hr) || !dlg) return {};

    DWORD opts = 0;
    if (SUCCEEDED(dlg->GetOptions(&opts))) {
        opts |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST;
        if (pick_folder) {
            opts |= FOS_PICKFOLDERS;
        } else {
            opts |= FOS_FILEMUSTEXIST;
        }
        dlg->SetOptions(opts);
    }
    dlg->SetTitle(pick_folder ? L"Select locked folder to inspect" : L"Select locked file to inspect");

    std::wstring result;
    if (SUCCEEDED(dlg->Show(owner))) {
        IShellItem* item = nullptr;
        if (SUCCEEDED(dlg->GetResult(&item)) && item) {
            PWSTR raw_path = nullptr;
            if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &raw_path)) && raw_path) {
                result = raw_path;
                CoTaskMemFree(raw_path);
            }
            item->Release();
        }
    }
    dlg->Release();
    return result;
}

class MainWindow {
public:
    explicit MainWindow(const GuiLaunchOptions& opts) : opts_(opts) {}

    ~MainWindow() {
        remove_tray_icon();
        stop_worker();
        if (webview_) {
            webview_->Release();
            webview_ = nullptr;
        }
        if (controller_) {
            controller_->Close();
            controller_->Release();
            controller_ = nullptr;
        }
        if (tray_icon_) {
            DestroyIcon(tray_icon_);
            tray_icon_ = nullptr;
        }
        if (bg_brush_) {
            DeleteObject(bg_brush_);
            bg_brush_ = nullptr;
        }
    }

    int run(HINSTANCE hinst) {
        const bool interactive = opts_.capture_preview_path.empty();
        UniqueHandle single_instance_mutex;
        if (interactive) {
            single_instance_mutex.reset(
                CreateMutexW(nullptr, FALSE, L"Local\\Ring3Labs_ProcRay_SingleInstance"));
            if (single_instance_mutex && GetLastError() == ERROR_ALREADY_EXISTS) {
                if (HWND existing = FindWindowW(L"ProcRayMainWindowClass", nullptr)) {
                    PostMessageW(existing, WM_APP_SHOW_WINDOW, 0, 0);
                    return 0;
                }
            }
        }

        taskbar_created_msg_ = RegisterWindowMessageW(L"TaskbarCreated");
        bg_brush_ = CreateSolidBrush(RGB(9, 9, 11));
        tray_icon_ = static_cast<HICON>(LoadImageW(
            hinst, MAKEINTRESOURCEW(IDI_APPICON), IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR));

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = &MainWindow::StaticWndProc;
        wc.hInstance = hinst;
        wc.hIcon = LoadIconW(hinst, MAKEINTRESOURCEW(IDI_APPICON));
        wc.hIconSm = tray_icon_ ? tray_icon_ : LoadIconW(hinst, MAKEINTRESOURCEW(IDI_APPICON));
        wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
        wc.hbrBackground = bg_brush_;
        wc.lpszClassName = L"ProcRayMainWindowClass";
        RegisterClassExW(&wc);

        const int init_w = interactive ? 1240 : 1280;
        const int init_h = 800;

        int screen_w = GetSystemMetrics(SM_CXSCREEN);
        int screen_h = GetSystemMetrics(SM_CYSCREEN);
        int pos_x = std::max(40, (screen_w - init_w) / 2);
        int pos_y = std::max(30, (screen_h - init_h) / 2);

        hwnd_ = CreateWindowExW(
            0, wc.lpszClassName, L"ProcRay — Process, Lock & Port X-Ray",
            WS_OVERLAPPEDWINDOW, pos_x, pos_y, init_w, init_h,
            nullptr, nullptr, hinst, this);
        if (!hwnd_) return 1;

        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd_, kDwmUseImmersiveDarkMode, &dark, sizeof(dark));
        DragAcceptFiles(hwnd_, TRUE);

        if (interactive) {
            add_tray_icon();
        }

        start_worker();
        ShowWindow(hwnd_, interactive ? SW_SHOW : SW_SHOWNOACTIVATE);
        UpdateWindow(hwnd_);

        init_webview();

        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }

        remove_tray_icon();
        stop_worker();
        return exit_code_;
    }

private:
    GuiLaunchOptions opts_;
    HWND hwnd_ = nullptr;
    HBRUSH bg_brush_ = nullptr;
    HICON tray_icon_ = nullptr;
    NOTIFYICONDATAW nid_{};
    bool tray_added_ = false;
    bool really_quit_ = false;
    UINT taskbar_created_msg_ = 0;
    ICoreWebView2Controller* controller_ = nullptr;
    ICoreWebView2* webview_ = nullptr;
    int exit_code_ = 0;

    // Background worker queue
    std::thread worker_;
    std::mutex in_mtx_;
    std::condition_variable in_cv_;
    std::queue<std::string> inbound_;
    bool stop_ = false;

    std::mutex out_mtx_;
    std::queue<std::string> outbound_;

    static LRESULT CALLBACK StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        MainWindow* self = nullptr;
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            self = static_cast<MainWindow*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
            self->hwnd_ = hwnd;
        } else {
            self = reinterpret_cast<MainWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }
        if (self) {
            return self->wnd_proc(hwnd, msg, wp, lp);
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    LRESULT wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (taskbar_created_msg_ != 0 && msg == taskbar_created_msg_ &&
            opts_.capture_preview_path.empty()) {
            tray_added_ = false;
            add_tray_icon();
            return 0;
        }

        switch (msg) {
            case WM_SIZE:
                resize_webview();
                if (webview_) {
                    JsonValue st = JsonValue::make_object();
                    st.set("type", "window_state");
                    st.set("minimized", wp == SIZE_MINIMIZED);
                    post_json_to_ui(st.dump());
                }
                return 0;

            case WM_GETMINMAXINFO: {
                auto* mmi = reinterpret_cast<MINMAXINFO*>(lp);
                mmi->ptMinTrackSize.x = 900;
                mmi->ptMinTrackSize.y = 580;
                return 0;
            }

            case WM_DROPFILES: {
                HDROP hdrop = reinterpret_cast<HDROP>(wp);
                wchar_t path_buf[4096]{};
                if (DragQueryFileW(hdrop, 0, path_buf, _countof(path_buf)) > 0) {
                    restore_from_tray();
                    JsonValue msg_j = JsonValue::make_object();
                    msg_j.set("type", "picked_path");
                    msg_j.set("path", WideToUtf8(path_buf));
                    post_json_to_ui(msg_j.dump());

                    JsonValue req = JsonValue::make_object();
                    req.set("action", "locks");
                    req.set("path", WideToUtf8(path_buf));
                    enqueue_worker(req.dump());
                }
                DragFinish(hdrop);
                return 0;
            }

            case WM_APP_IPC_FLUSH:
                flush_outbound();
                return 0;

            case WM_APP_SHOW_WINDOW:
                restore_from_tray();
                return 0;

            case WM_APP_TRAY:
                if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK) {
                    restore_from_tray();
                } else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
                    show_tray_menu();
                }
                return 0;

            case WM_COMMAND:
                switch (LOWORD(wp)) {
                    case IDM_TRAY_OPEN:
                        restore_from_tray();
                        return 0;
                    case IDM_TRAY_LOCKS:
                        restore_from_tray("locks");
                        return 0;
                    case IDM_TRAY_PORTS:
                        restore_from_tray("ports");
                        return 0;
                    case IDM_TRAY_QUIT:
                        really_quit_ = true;
                        DestroyWindow(hwnd);
                        return 0;
                }
                break;

            case WM_CLOSE:
                if (tray_added_ && !really_quit_ && opts_.capture_preview_path.empty()) {
                    hide_to_tray();
                    return 0;
                }
                DestroyWindow(hwnd);
                return 0;

            case WM_QUERYENDSESSION:
                really_quit_ = true;
                return TRUE;

            case WM_TIMER:
                if (wp == IDT_CAPTURE_PREVIEW) {
                    KillTimer(hwnd, IDT_CAPTURE_PREVIEW);
                    capture_preview_and_close();
                    return 0;
                }
                break;

            case WM_DESTROY:
                remove_tray_icon();
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void add_tray_icon() {
        if (!hwnd_ || tray_added_) return;
        nid_ = {};
        nid_.cbSize = sizeof(nid_);
        nid_.hWnd = hwnd_;
        nid_.uID = 1;
        nid_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        nid_.uCallbackMessage = WM_APP_TRAY;
        nid_.hIcon = tray_icon_ ? tray_icon_ : LoadIconW(nullptr, IDI_APPLICATION);
        wcscpy_s(nid_.szTip, L"ProcRay — Process, Lock & Port X-Ray");
        tray_added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
    }

    void remove_tray_icon() {
        if (!tray_added_) return;
        Shell_NotifyIconW(NIM_DELETE, &nid_);
        tray_added_ = false;
    }

    void hide_to_tray() {
        if (!hwnd_) return;
        if (!tray_added_ && opts_.capture_preview_path.empty()) {
            add_tray_icon();
        }
        ShowWindow(hwnd_, SW_HIDE);
        if (webview_) {
            JsonValue st = JsonValue::make_object();
            st.set("type", "window_state");
            st.set("minimized", true);
            post_json_to_ui(st.dump());
        }
        SetProcessWorkingSetSize(GetCurrentProcess(), static_cast<SIZE_T>(-1),
                                 static_cast<SIZE_T>(-1));
    }

    void restore_from_tray(const char* target_tab = nullptr) {
        if (!hwnd_) return;
        if (IsIconic(hwnd_)) {
            ShowWindow(hwnd_, SW_RESTORE);
        } else {
            ShowWindow(hwnd_, SW_SHOW);
        }
        SetForegroundWindow(hwnd_);
        resize_webview();
        if (webview_) {
            JsonValue st = JsonValue::make_object();
            st.set("type", "window_state");
            st.set("minimized", false);
            post_json_to_ui(st.dump());
            if (target_tab && *target_tab) {
                JsonValue tab_msg = JsonValue::make_object();
                tab_msg.set("type", "switch_tab");
                tab_msg.set("tab", target_tab);
                post_json_to_ui(tab_msg.dump());
            }
        }
    }

    void show_tray_menu() {
        HMENU menu = CreatePopupMenu();
        if (!menu) return;
        AppendMenuW(menu, MF_STRING, IDM_TRAY_OPEN, L"Open ProcRay");
        SetMenuDefaultItem(menu, IDM_TRAY_OPEN, FALSE);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_LOCKS, L"File Unlocker");
        AppendMenuW(menu, MF_STRING, IDM_TRAY_PORTS, L"Port Radar");
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_QUIT, L"Quit ProcRay");

        POINT pt{};
        GetCursorPos(&pt);
        SetForegroundWindow(hwnd_);
        TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN | TPM_LEFTALIGN,
                       pt.x, pt.y, 0, hwnd_, nullptr);
        PostMessageW(hwnd_, WM_NULL, 0, 0);
        DestroyMenu(menu);
    }

    void resize_webview() {
        if (!controller_ || !hwnd_) return;
        RECT rc{};
        GetClientRect(hwnd_, &rc);
        controller_->put_Bounds(rc);
    }

    void post_json_to_ui(const std::string& json_utf8) {
        if (!webview_) return;
        std::wstring wide = Utf8ToWide(json_utf8);
        webview_->PostWebMessageAsJson(wide.c_str());
    }

    void enqueue_outbound(std::string json_utf8) {
        {
            std::lock_guard<std::mutex> lk(out_mtx_);
            outbound_.push(std::move(json_utf8));
        }
        if (hwnd_) {
            PostMessageW(hwnd_, WM_APP_IPC_FLUSH, 0, 0);
        }
    }

    void flush_outbound() {
        std::queue<std::string> batch;
        {
            std::lock_guard<std::mutex> lk(out_mtx_);
            std::swap(batch, outbound_);
        }
        while (!batch.empty()) {
            post_json_to_ui(batch.front());
            batch.pop();
        }
    }

    void enqueue_worker(std::string req_utf8) {
        {
            std::lock_guard<std::mutex> lk(in_mtx_);
            if (inbound_.size() > 32) {
                // Keep queue lean under heavy spam on weak PCs
                inbound_.pop();
            }
            inbound_.push(std::move(req_utf8));
        }
        in_cv_.notify_one();
    }

    void start_worker() {
        worker_ = std::thread([this]() { worker_loop(); });
    }

    void stop_worker() {
        {
            std::lock_guard<std::mutex> lk(in_mtx_);
            stop_ = true;
        }
        in_cv_.notify_all();
        if (worker_.joinable()) {
            worker_.join();
        }
    }

    void worker_loop() {
        ProcessScanner scanner;
        IconCache icon_cache;
        scanner.capture_snapshot(); // Prime CPU baseline immediately

        auto collect_new_icons = [&](const JsonValue& list_arr) -> JsonValue {
            JsonValue icons = JsonValue::make_object();
            if (!list_arr.is_array()) return icons;
            for (const auto& item : list_arr.as_array()) {
                std::string p = item.get_string("exe_path");
                if (p.empty()) continue;
                const std::string& uri = icon_cache.get_or_extract(p);
                if (!uri.empty() && icon_cache.mark_unsent(p)) {
                    icons.set(ToLowerAscii(p), uri);
                }
            }
            return icons;
        };

        for (;;) {
            std::string raw;
            {
                std::unique_lock<std::mutex> lk(in_mtx_);
                in_cv_.wait(lk, [this]() { return stop_ || !inbound_.empty(); });
                if (stop_) break;
                raw = std::move(inbound_.front());
                inbound_.pop();
            }

            JsonValue req;
            std::string err;
            if (!ParseJson(raw, req, err) || !req.is_object()) continue;

            const std::string action = req.get_string("action");

            if (action == "init") {
                icon_cache.reset_sent();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "init");
                msg.set("version", kProcRayVersion);
                msg.set("exe_path", WideToUtf8(GetSelfExePath()));
                msg.set("is_elevated", IsProcessElevated());
                msg.set("privacy_default", !opts_.capture_preview_path.empty());
                enqueue_outbound(msg.dump());

                auto snap = scanner.capture_snapshot();
                auto listen_ports = PortScanner::scan(0, true);
                JsonValue snap_json = ProcessScanner::snapshot_to_json(snap, 160, "", "cpu");
                JsonValue new_icons = snap_json.find("processes")
                                          ? collect_new_icons(*snap_json.find("processes"))
                                          : JsonValue::make_object();
                JsonValue snap_msg = JsonValue::make_object();
                snap_msg.set("type", "snapshot");
                snap_msg.set("data", std::move(snap_json));
                snap_msg.set("listening_ports", static_cast<uint64_t>(listen_ports.size()));
                if (!new_icons.as_object().empty()) {
                    snap_msg.set("icons", std::move(new_icons));
                }
                enqueue_outbound(snap_msg.dump());
            } else if (action == "snapshot") {
                std::string filter = req.get_string("filter");
                std::string sort_by = req.get_string("sort_by", "cpu");
                auto snap = scanner.capture_snapshot();
                auto listen_ports = PortScanner::scan(0, true);
                JsonValue snap_json = ProcessScanner::snapshot_to_json(snap, 160, filter, sort_by);
                JsonValue new_icons = snap_json.find("processes")
                                          ? collect_new_icons(*snap_json.find("processes"))
                                          : JsonValue::make_object();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "snapshot");
                msg.set("data", std::move(snap_json));
                msg.set("listening_ports", static_cast<uint64_t>(listen_ports.size()));
                if (!new_icons.as_object().empty()) {
                    msg.set("icons", std::move(new_icons));
                }
                enqueue_outbound(msg.dump());
            } else if (action == "ports") {
                int64_t port_i = req.get_int("port", 0);
                uint16_t port = (port_i > 0 && port_i <= 65535) ? static_cast<uint16_t>(port_i) : 0;
                bool listen_only = req.get_bool("listening_only", false);
                auto entries = PortScanner::scan(port, listen_only);
                JsonValue pjson = PortScanner::to_json(entries);
                JsonValue new_icons = pjson.find("ports")
                                          ? collect_new_icons(*pjson.find("ports"))
                                          : JsonValue::make_object();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "ports");
                msg.set("data", std::move(pjson));
                if (!new_icons.as_object().empty()) {
                    msg.set("icons", std::move(new_icons));
                }
                enqueue_outbound(msg.dump());
            } else if (action == "locks") {
                std::wstring path = Utf8ToWide(req.get_string("path"));
                auto res = LockScanner::scan(path);
                JsonValue ljson = LockScanner::to_json(res);
                JsonValue new_icons = ljson.find("holders")
                                          ? collect_new_icons(*ljson.find("holders"))
                                          : JsonValue::make_object();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "locks");
                msg.set("data", std::move(ljson));
                if (!new_icons.as_object().empty()) {
                    msg.set("icons", std::move(new_icons));
                }
                enqueue_outbound(msg.dump());
            } else if (action == "inspect") {
                DWORD pid = static_cast<DWORD>(std::max<int64_t>(0, req.get_int("pid", 0)));
                auto details = scanner.inspect_process(pid);
                auto ports = PortScanner::scan(0, false, pid);
                JsonValue d_json = ProcessScanner::details_to_json(details);
                JsonValue p_json = PortScanner::to_json(ports);
                if (const auto* parr = p_json.find("ports")) d_json.set("ports", *parr);
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "inspect");
                msg.set("data", std::move(d_json));
                enqueue_outbound(msg.dump());
            } else if (action == "kill") {
                DWORD pid = static_cast<DWORD>(std::max<int64_t>(0, req.get_int("pid", 0)));
                auto res = scanner.terminate_process(pid);
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "kill_result");
                msg.set("data", ProcessScanner::kill_result_to_json(res));
                enqueue_outbound(msg.dump());
            } else if (action == "reveal") {
                std::wstring path = Utf8ToWide(req.get_string("path"));
                bool ok = RevealInExplorer(path);
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "toast");
                msg.set("ok", ok);
                msg.set("message", ok ? "Opened in File Explorer." : "File path not accessible.");
                enqueue_outbound(msg.dump());
            }
        }
    }

    void handle_ui_message(const std::string& raw_json) {
        JsonValue req;
        std::string err;
        if (!ParseJson(raw_json, req, err) || !req.is_object()) return;

        const std::string action = req.get_string("action");
        if (action == "hide_to_tray") {
            hide_to_tray();
            return;
        }
        if (action == "elevate") {
            if (IsProcessElevated()) return;
            std::wstring self = GetSelfExePath();
            auto res = reinterpret_cast<intptr_t>(
                ShellExecuteW(hwnd_, L"runas", self.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
            if (res > 32) {
                really_quit_ = true;
                DestroyWindow(hwnd_);
            } else {
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "toast");
                msg.set("ok", false);
                msg.set("message", "Administrator elevation was cancelled.");
                post_json_to_ui(msg.dump());
            }
            return;
        }
        if (action == "pick_file" || action == "pick_folder") {
            std::wstring picked = ShowNativePicker(hwnd_, action == "pick_folder");
            if (!picked.empty()) {
                std::string utf8 = WideToUtf8(picked);
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "picked_path");
                msg.set("path", utf8);
                post_json_to_ui(msg.dump());

                JsonValue scan_req = JsonValue::make_object();
                scan_req.set("action", "locks");
                scan_req.set("path", utf8);
                enqueue_worker(scan_req.dump());
            }
            return;
        }

        enqueue_worker(raw_json);
    }

    void init_webview() {
        const std::wstring data_dir = GetWebViewDataDir();
        auto* env_handler = new EnvCompletedHandler(
            [this](HRESULT hr, ICoreWebView2Environment* env) {
                if (FAILED(hr) || !env) {
                    exit_code_ = 1;
                    if (opts_.capture_preview_path.empty()) {
                        MessageBoxW(
                            hwnd_,
                            L"Microsoft Edge WebView2 Runtime is required for GUI mode.\n"
                            L"CLI (`procray ps|port|lock`) and MCP (`procray --mcp`) work without WebView2.",
                            L"ProcRay — WebView2 Not Found", MB_OK | MB_ICONERROR);
                    }
                    PostMessageW(hwnd_, WM_CLOSE, 0, 0);
                    return;
                }

                auto* ctrl_handler = new ControllerCompletedHandler(
                    [this](HRESULT chr, ICoreWebView2Controller* ctrl) {
                        if (FAILED(chr) || !ctrl) {
                            exit_code_ = 1;
                            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
                            return;
                        }
                        controller_ = ctrl;
                        controller_->AddRef();
                        controller_->get_CoreWebView2(&webview_);

                        ICoreWebView2Controller2* ctrl2 = nullptr;
                        if (SUCCEEDED(controller_->QueryInterface(IID_PPV_ARGS(&ctrl2))) && ctrl2) {
                            COREWEBVIEW2_COLOR bg{255, 9, 9, 11};
                            ctrl2->put_DefaultBackgroundColor(bg);
                            ctrl2->Release();
                        }

                        if (webview_) {
                            ICoreWebView2Settings* settings = nullptr;
                            if (SUCCEEDED(webview_->get_Settings(&settings)) && settings) {
                                settings->put_IsStatusBarEnabled(FALSE);
                                settings->put_AreDefaultContextMenusEnabled(FALSE);
                                settings->put_IsZoomControlEnabled(FALSE);
                                settings->Release();
                            }

                            EventRegistrationToken msg_tok{};
                            auto* msg_handler = new WebMessageHandler(
                                [this](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) {
                                    LPWSTR raw = nullptr;
                                    if (SUCCEEDED(args->get_WebMessageAsJson(&raw)) && raw) {
                                        handle_ui_message(WideToUtf8(raw));
                                        CoTaskMemFree(raw);
                                    }
                                });
                            webview_->add_WebMessageReceived(msg_handler, &msg_tok);
                            msg_handler->Release();

                            if (!opts_.capture_preview_path.empty()) {
                                EventRegistrationToken nav_tok{};
                                auto* nav_handler = new NavCompletedHandler(
                                    [this](ICoreWebView2*, ICoreWebView2NavigationCompletedEventArgs*) {
                                        SetTimer(hwnd_, IDT_CAPTURE_PREVIEW, 2400, nullptr);
                                    });
                                webview_->add_NavigationCompleted(nav_handler, &nav_tok);
                                nav_handler->Release();
                            }

                            resize_webview();
                            std::wstring html = Utf8ToWide(BuildUiHtml());
                            webview_->NavigateToString(html.c_str());
                        }
                    });
                env->CreateCoreWebView2Controller(hwnd_, ctrl_handler);
                ctrl_handler->Release();
            });

        HRESULT hr = CreateCoreWebView2EnvironmentWithOptions(
            nullptr, data_dir.c_str(), nullptr, env_handler);
        env_handler->Release();
        if (FAILED(hr)) {
            exit_code_ = 1;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
        }
    }

    void capture_preview_and_close() {
        if (!webview_ || opts_.capture_preview_path.empty()) {
            exit_code_ = 1;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        }
        IStream* stream = nullptr;
        HRESULT hr = SHCreateStreamOnFileEx(
            opts_.capture_preview_path.c_str(),
            STGM_CREATE | STGM_WRITE | STGM_SHARE_EXCLUSIVE,
            FILE_ATTRIBUTE_NORMAL, TRUE, nullptr, &stream);
        if (FAILED(hr) || !stream) {
            exit_code_ = 1;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        }

        auto* handler = new CaptureCompletedHandler([this, stream](HRESULT cap_hr) {
            stream->Commit(STGC_DEFAULT);
            stream->Release();
            exit_code_ = SUCCEEDED(cap_hr) ? 0 : 1;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
        });
        hr = webview_->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, stream, handler);
        handler->Release();
        if (FAILED(hr)) {
            stream->Release();
            exit_code_ = 1;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
        }
    }
};

} // namespace

int RunGuiApp(HINSTANCE hinstance, const GuiLaunchOptions& options) {
    HRESULT com_hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    MainWindow win(options);
    int rc = win.run(hinstance);
    if (SUCCEEDED(com_hr)) {
        CoUninitialize();
    }
    return rc;
}

} // namespace procray
