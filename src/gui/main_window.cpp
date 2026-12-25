#include "gui/main_window.hpp"
#include "cli/cli_runner.hpp"
#include "core/hardware_monitor.hpp"
#include "core/icon_cache.hpp"
#include "core/json.hpp"
#include "core/lock_scanner.hpp"
#include "core/port_scanner.hpp"
#include "core/process_scanner.hpp"
#include "core/settings.hpp"
#include "core/updater.hpp"
#include "gui/tray_icon_renderer.hpp"
#include "gui/ui_bundle.hpp"
#include "resource.h"

#include <dwmapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <shobjidl.h>
#include <windowsx.h>
#include <WebView2.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cwchar>
#include <functional>
#include <memory>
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
constexpr UINT WM_APP_AUTO_INSTALL_READY = WM_APP + 4;
constexpr UINT WM_APP_UPDATE_NOTIFY = WM_APP + 5;
constexpr UINT WM_APP_TRAY_SAMPLE = WM_APP + 6;
constexpr UINT_PTR IDT_CAPTURE_PREVIEW = 9001;
constexpr UINT_PTR IDT_AUTO_UPDATE_CHECK = 9002;
constexpr UINT_PTR IDT_PERIODIC_UPDATE_CHECK = 9003;
constexpr UINT_PTR IDT_TRAY_TICK = 9004;
constexpr DWORD kDwmUseImmersiveDarkMode = 20;
constexpr DWORD kDwmUseImmersiveDarkModeLegacy = 19;
constexpr DWORD kDwmWindowCornerPreference = 33;
constexpr DWORD kDwmBorderColor = 34;
constexpr DWORD kDwmCornerRound = 2;

constexpr UINT IDM_TRAY_STATUS = 40000;
constexpr UINT IDM_TRAY_OPEN = 40001;
constexpr UINT IDM_TRAY_HARDWARE = 40002;
constexpr UINT IDM_TRAY_LOCKS = 40003;
constexpr UINT IDM_TRAY_PORTS = 40004;
constexpr UINT IDM_TRAY_SETTINGS = 40005;
constexpr UINT IDM_TRAY_QUIT = 40006;
constexpr UINT IDM_TRAY_TOPMOST = 40007;
constexpr UINT IDM_TRAY_ICON_LOGO = 40010;
constexpr UINT IDM_TRAY_ICON_BAR = 40011;
constexpr UINT IDM_TRAY_ICON_CPU_PCT = 40012;
constexpr UINT IDM_TRAY_ICON_RAM_PCT = 40013;
constexpr UINT IDM_TRAY_ICON_GPU_TEMP = 40014;
constexpr UINT IDM_TRAY_ICON_CPU_TEMP = 40015;

struct NativeStrings {
    const wchar_t* window_title;
    const wchar_t* tray_open;
    const wchar_t* tray_hardware;
    const wchar_t* tray_locks;
    const wchar_t* tray_ports;
    const wchar_t* tray_settings;
    const wchar_t* tray_quit;
    const wchar_t* pick_file_title;
    const wchar_t* pick_folder_title;
    const wchar_t* upd_avail_title;
    const wchar_t* upd_avail_body;
    const wchar_t* upd_ready_title;
    const wchar_t* upd_ready_body;
    const wchar_t* tray_icon_menu;
    const wchar_t* tray_icon_logo;
    const wchar_t* tray_icon_bar;
    const wchar_t* tray_icon_cpu_pct;
    const wchar_t* tray_icon_ram_pct;
    const wchar_t* tray_icon_gpu_temp;
    const wchar_t* tray_icon_cpu_temp;
    const wchar_t* tray_topmost;
};

NativeStrings GetNativeStrings(std::string_view lang) {
    if (lang == "ru") {
        return {
            L"ProcRay - мониторинг",
            L"Открыть ProcRay",
            L"Железо (GPU / SSD)",
            L"Разблокировка файлов",
            L"Радар портов",
            L"Настройки",
            L"Выйти из ProcRay",
            L"Выберите заблокированный файл",
            L"Выберите заблокированную папку",
            L"Доступно обновление ProcRay",
            L"Найдена версия v%s. Нажмите, чтобы скачать и установить.",
            L"Обновление ProcRay готово",
            L"Версия v%s скачана и проверена (SHA-256). Нажмите для перезапуска.",
            L"Иконка в трее",
            L"Логотип ProcRay",
            L"Шкала загрузки ЦП",
            L"Загрузка ЦП (%)",
            L"Загрузка ОЗУ (%)",
            L"Температура GPU (°C)",
            L"Температура CPU (°C)",
            L"Поверх всех окон",
        };
    }
    if (lang == "uk") {
        return {
            L"ProcRay - моніторинг",
            L"Відкрити ProcRay",
            L"Залізо (GPU / SSD)",
            L"Розблокування файлів",
            L"Радар портів",
            L"Налаштування",
            L"Вийти з ProcRay",
            L"Оберіть заблокований файл",
            L"Оберіть заблоковану папку",
            L"Доступне оновлення ProcRay",
            L"Знайдено версію v%s. Натисніть, щоб завантажити та оновити.",
            L"Оновлення ProcRay готове",
            L"Версію v%s завантажено та перевірено (SHA-256). Натисніть для перезапуску.",
            L"Іконка в треї",
            L"Логотип ProcRay",
            L"Шкала завантаження ЦП",
            L"Завантаження ЦП (%)",
            L"Завантаження ОЗП (%)",
            L"Температура GPU (°C)",
            L"Температура CPU (°C)",
            L"Поверх усіх вікон",
        };
    }
    if (lang == "de") {
        return {
            L"ProcRay - Monitor",
            L"ProcRay öffnen",
            L"Hardware (GPU / SSD)",
            L"Datei-Entsperrer",
            L"Port-Radar",
            L"Einstellungen",
            L"ProcRay beenden",
            L"Gesperrte Datei auswählen",
            L"Gesperrten Ordner auswählen",
            L"ProcRay-Update verfügbar",
            L"Version v%s ist verfügbar. Klicken zum Herunterladen & Installieren.",
            L"ProcRay-Update bereit",
            L"Version v%s wurde geprüft (SHA-256). Klicken zum Neustart.",
            L"Tray-Symbol",
            L"ProcRay-Logo",
            L"CPU-Balken",
            L"CPU-Last (%)",
            L"RAM-Auslastung (%)",
            L"GPU-Temperatur (°C)",
            L"CPU-Temperatur (°C)",
            L"Immer im Vordergrund",
        };
    }
    if (lang == "es") {
        return {
            L"ProcRay - Monitor",
            L"Abrir ProcRay",
            L"Hardware (GPU / SSD)",
            L"Desbloqueador de archivos",
            L"Radar de puertos",
            L"Configuración",
            L"Salir de ProcRay",
            L"Seleccionar archivo bloqueado",
            L"Seleccionar carpeta bloqueada",
            L"Actualización de ProcRay disponible",
            L"Versión v%s disponible. Haz clic para descargar e instalar.",
            L"Actualización de ProcRay lista",
            L"Versión v%s verificada (SHA-256). Haz clic para reiniciar.",
            L"Icono de bandeja",
            L"Logo de ProcRay",
            L"Barra de CPU",
            L"Carga de CPU (%)",
            L"Uso de RAM (%)",
            L"Temp. GPU (°C)",
            L"Temp. CPU (°C)",
            L"Siempre encima",
        };
    }
    if (lang == "zh") {
        return {
            L"ProcRay - 系统监控",
            L"打开 ProcRay",
            L"硬件监控 (GPU / SSD)",
            L"文件解锁器",
            L"端口雷达",
            L"设置",
            L"退出 ProcRay",
            L"选择要检查的锁定文件",
            L"选择要检查的锁定文件夹",
            L"发现 ProcRay 新版本",
            L"新版本 v%s 已发布，点击下载并安装。",
            L"ProcRay 更新已就绪",
            L"版本 v%s 已下载并完成 SHA-256 校验，点击重启应用。",
            L"托盘图标",
            L"ProcRay 图标",
            L"CPU 负载条",
            L"CPU 负载 (%)",
            L"内存占用 (%)",
            L"GPU 温度 (°C)",
            L"CPU 温度 (°C)",
            L"窗口置顶",
        };
    }
    return {
        L"ProcRay - Monitor",
        L"Open ProcRay",
        L"Hardware (GPU / SSD)",
        L"File Unlocker",
        L"Port Radar",
        L"Settings",
        L"Quit ProcRay",
        L"Select locked file to inspect",
        L"Select locked folder to inspect",
        L"ProcRay Update Available",
        L"Version v%s is available. Click to download and install.",
        L"ProcRay Update Ready",
        L"Version v%s is downloaded and SHA-256 verified. Click to restart.",
        L"Tray Icon",
        L"ProcRay Logo",
        L"CPU Load Bar",
        L"CPU Load (%)",
        L"RAM Usage (%)",
        L"GPU Temp (°C)",
        L"CPU Temp (°C)",
        L"Always on Top",
    };
}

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
    std::wstring dir = GetAppDataDir() + L"\\WebView2";
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    return dir;
}

std::wstring ShowNativePicker(HWND owner, bool pick_folder, const wchar_t* title) {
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
    if (title && *title) {
        dlg->SetTitle(title);
    }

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

bool IsAllowedExternalUrl(std::string_view url) {
    return url.rfind("https://github.com/ring3labs/", 0) == 0 ||
           url == "https://github.com/ring3labs" ||
           url == "https://ring3labs.dev" ||
           url.rfind("https://ring3labs.dev/", 0) == 0;
}

// Shared lifetime-safe bridge for detached updater threads so window teardown can never UAF
struct UiBridge {
    std::mutex mtx;
    HWND hwnd = nullptr;
    bool alive = true;
    std::queue<std::string> outbound;

    std::mutex update_mtx;
    bool update_busy = false;
    UpdateCheckResult last_check{};
    std::wstring staged_update_path;
    std::string pending_notify_status;
    std::string pending_notify_version;

    TrayIconSample tray_sample{};
    bool has_disk_temp = false;
    int disk_temp_c = 0;
    bool has_tray_sample = false;

    void publish_tray_sample(const TrayIconSample& s, bool has_dt, int dt_c) {
        HWND target = nullptr;
        {
            std::lock_guard<std::mutex> lk(mtx);
            if (!alive || !hwnd) return;
            tray_sample = s;
            has_disk_temp = has_dt;
            disk_temp_c = dt_c;
            has_tray_sample = true;
            target = hwnd;
        }
        PostMessageW(target, WM_APP_TRAY_SAMPLE, 0, 0);
    }

    void enqueue_outbound(std::string json_utf8) {
        HWND target = nullptr;
        {
            std::lock_guard<std::mutex> lk(mtx);
            if (!alive || !hwnd) return;
            outbound.push(std::move(json_utf8));
            target = hwnd;
        }
        PostMessageW(target, WM_APP_IPC_FLUSH, 0, 0);
    }

    void post_auto_install_ready() {
        HWND target = nullptr;
        {
            std::lock_guard<std::mutex> lk(mtx);
            if (!alive || !hwnd) return;
            target = hwnd;
        }
        PostMessageW(target, WM_APP_AUTO_INSTALL_READY, 0, 0);
    }

    void post_update_notify(std::string status, std::string version) {
        HWND target = nullptr;
        {
            std::lock_guard<std::mutex> lk(mtx);
            if (!alive || !hwnd) return;
            pending_notify_status = std::move(status);
            pending_notify_version = std::move(version);
            target = hwnd;
        }
        PostMessageW(target, WM_APP_UPDATE_NOTIFY, 0, 0);
    }
};

class MainWindow {
public:
    explicit MainWindow(const GuiLaunchOptions& opts)
        : opts_(opts), bridge_(std::make_shared<UiBridge>()) {}

    ~MainWindow() {
        {
            std::lock_guard<std::mutex> lk(bridge_->mtx);
            bridge_->alive = false;
            bridge_->hwnd = nullptr;
        }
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
        if (dynamic_tray_icon_) {
            DestroyIcon(dynamic_tray_icon_);
            dynamic_tray_icon_ = nullptr;
        }
        if (bg_brush_) {
            DeleteObject(bg_brush_);
            bg_brush_ = nullptr;
        }
    }

    int run(HINSTANCE hinst) {
        const bool interactive = opts_.capture_preview_path.empty();
        if (interactive) {
            single_instance_mutex_.reset(
                CreateMutexW(nullptr, FALSE, L"Local\\Ring3Labs_ProcRay_SingleInstance"));
            if (single_instance_mutex_ && GetLastError() == ERROR_ALREADY_EXISTS) {
                if (!opts_.start_minimized) {
                    if (HWND existing = FindWindowW(L"ProcRayMainWindowClass", nullptr)) {
                        PostMessageW(existing, WM_APP_SHOW_WINDOW, 0, 0);
                    }
                }
                return 0;
            }
            settings_ = LoadSettingsFromDisk(true);
        } else {
            settings_ = DefaultSettings();
            settings_.privacy_mode = true;
            settings_.auto_check_updates = false;
            settings_.theme = opts_.override_theme.empty() ? "dark" : opts_.override_theme;
            settings_.language = opts_.override_lang.empty() ? "en" : opts_.override_lang;
            SanitizeSettings(settings_);
        }

        const bool is_dark = ResolveEffectiveTheme(settings_.theme) == "dark";
        const NativeStrings strings = GetNativeStrings(ResolveEffectiveLanguage(settings_.language));

        taskbar_created_msg_ = RegisterWindowMessageW(L"TaskbarCreated");
        bg_brush_ = CreateSolidBrush(is_dark ? RGB(11, 11, 14) : RGB(255, 255, 255));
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

        int init_w = interactive ? 1240 : 1280;
        int init_h = 800;
        int screen_w = GetSystemMetrics(SM_CXSCREEN);
        int screen_h = GetSystemMetrics(SM_CYSCREEN);
        int pos_x = std::max(40, (screen_w - init_w) / 2);
        int pos_y = std::max(30, (screen_h - init_h) / 2);
        bool start_maximized = false;

        if (interactive && settings_.remember_window_bounds && settings_.has_window_bounds) {
            RECT saved{settings_.window_x, settings_.window_y,
                       settings_.window_x + settings_.window_w,
                       settings_.window_y + settings_.window_h};
            HMONITOR mon = MonitorFromRect(&saved, MONITOR_DEFAULTTONULL);
            if (mon) {
                MONITORINFO mi{};
                mi.cbSize = sizeof(mi);
                if (GetMonitorInfoW(mon, &mi)) {
                    const RECT& wa = mi.rcWork;
                    init_w = std::clamp(settings_.window_w, 900, static_cast<int>(wa.right - wa.left));
                    init_h = std::clamp(settings_.window_h, 580, static_cast<int>(wa.bottom - wa.top));
                    pos_x = std::clamp(settings_.window_x, static_cast<int>(wa.left),
                                       static_cast<int>(wa.right - init_w));
                    pos_y = std::clamp(settings_.window_y, static_cast<int>(wa.top),
                                       static_cast<int>(wa.bottom - init_h));
                    start_maximized = settings_.window_maximized;
                }
            }
        }

        const DWORD ex_style = (interactive && settings_.always_on_top) ? WS_EX_TOPMOST : 0;
        hwnd_ = CreateWindowExW(
            ex_style, wc.lpszClassName, strings.window_title,
            WS_OVERLAPPEDWINDOW, pos_x, pos_y, init_w, init_h,
            nullptr, nullptr, hinst, this);
        if (!hwnd_) return 1;

        {
            std::lock_guard<std::mutex> lk(bridge_->mtx);
            bridge_->hwnd = hwnd_;
        }

        apply_native_theme();
        DragAcceptFiles(hwnd_, TRUE);

        const bool launch_hidden = interactive && opts_.start_minimized;
        if (interactive && (settings_.show_tray_icon || launch_hidden)) {
            add_tray_icon();
        }

        start_worker();

        if (launch_hidden) {
            hidden_in_tray_ = true;
            ShowWindow(hwnd_, SW_HIDE);
        } else if (!interactive) {
            ShowWindow(hwnd_, SW_SHOWNOACTIVATE);
            UpdateWindow(hwnd_);
        } else {
            ShowWindow(hwnd_, start_maximized ? SW_SHOWMAXIMIZED : SW_SHOW);
            UpdateWindow(hwnd_);
        }

        init_webview();

        if (interactive) {
            if (settings_.auto_check_updates) {
                SetTimer(hwnd_, IDT_AUTO_UPDATE_CHECK, 4500, nullptr);
            }
            // Periodic 12-hour update check while ProcRay lives in tray
            SetTimer(hwnd_, IDT_PERIODIC_UPDATE_CHECK, 12 * 60 * 60 * 1000, nullptr);
        }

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
    std::shared_ptr<UiBridge> bridge_;
    UniqueHandle single_instance_mutex_;

    std::mutex settings_mtx_;
    AppSettings settings_{};

    HWND hwnd_ = nullptr;
    HBRUSH bg_brush_ = nullptr;
    HICON tray_icon_ = nullptr;
    HICON dynamic_tray_icon_ = nullptr;
    std::string last_tray_icon_key_;
    std::wstring last_tray_tip_;
    NOTIFYICONDATAW nid_{};
    bool tray_added_ = false;
    bool hidden_in_tray_ = false;
    bool really_quit_ = false;
    bool native_nc_drag_ = false;
    bool temp_tray_for_balloon_ = false;
    std::string last_balloon_key_;
    UINT taskbar_created_msg_ = 0;
    ICoreWebView2Controller* controller_ = nullptr;
    ICoreWebView2* webview_ = nullptr;
    int exit_code_ = 0;

    // Background telemetry worker queue
    std::thread worker_;
    std::mutex in_mtx_;
    std::condition_variable in_cv_;
    std::queue<std::string> inbound_;
    bool stop_ = false;

    AppSettings copy_settings() {
        std::lock_guard<std::mutex> lk(settings_mtx_);
        return settings_;
    }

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

    UINT get_dpi() const {
        if (!hwnd_) return 96;
        UINT dpi = GetDpiForWindow(hwnd_);
        return dpi ? dpi : 96;
    }

    LRESULT wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (taskbar_created_msg_ != 0 && msg == taskbar_created_msg_ &&
            opts_.capture_preview_path.empty()) {
            tray_added_ = false;
            AppSettings s = copy_settings();
            if (s.show_tray_icon || hidden_in_tray_) {
                add_tray_icon();
            }
            return 0;
        }

        switch (msg) {
            case WM_NCCALCSIZE: {
                if (wp == TRUE) {
                    auto* ncp = reinterpret_cast<NCCALCSIZE_PARAMS*>(lp);
                    const UINT dpi = get_dpi();
                    const int frame_x = GetSystemMetricsForDpi(SM_CXFRAME, dpi) +
                                        GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
                    const int frame_y = GetSystemMetricsForDpi(SM_CYFRAME, dpi) +
                                        GetSystemMetricsForDpi(SM_CXPADDEDBORDER, dpi);
                    if (IsZoomed(hwnd)) {
                        ncp->rgrc[0].left += frame_x;
                        ncp->rgrc[0].right -= frame_x;
                        ncp->rgrc[0].top += frame_y;
                        ncp->rgrc[0].bottom -= frame_y;
                    } else {
                        ncp->rgrc[0].left += frame_x;
                        ncp->rgrc[0].right -= frame_x;
                        ncp->rgrc[0].bottom -= frame_y;
                    }
                    return 0;
                }
                break;
            }

            case WM_NCHITTEST: {
                LRESULT def_hit = DefWindowProcW(hwnd, msg, wp, lp);
                if (def_hit != HTCLIENT) {
                    return def_hit;
                }
                POINT pt{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
                ScreenToClient(hwnd, &pt);
                RECT rc{};
                GetClientRect(hwnd, &rc);
                const UINT dpi = get_dpi();
                const int top_border = MulDiv(5, static_cast<int>(dpi), 96);
                const int corner_w = MulDiv(10, static_cast<int>(dpi), 96);
                const int caption_h = MulDiv(46, static_cast<int>(dpi), 96);

                if (!IsZoomed(hwnd) && pt.y >= 0 && pt.y < top_border) {
                    if (pt.x < corner_w) return HTTOPLEFT;
                    if (pt.x >= rc.right - corner_w) return HTTOPRIGHT;
                    return HTTOP;
                }
                if (pt.y >= 0 && pt.y < caption_h) {
                    return HTCAPTION;
                }
                return HTCLIENT;
            }

            case WM_ACTIVATE: {
                if (webview_) {
                    JsonValue st = JsonValue::make_object();
                    st.set("type", "window_focus");
                    st.set("focused", LOWORD(wp) != WA_INACTIVE);
                    post_json_to_ui(st.dump());
                }
                break;
            }

            case WM_SIZE:
                resize_webview();
                if (webview_) {
                    JsonValue st = JsonValue::make_object();
                    st.set("type", "window_state");
                    st.set("minimized", wp == SIZE_MINIMIZED || hidden_in_tray_);
                    st.set("maximized", wp == SIZE_MAXIMIZED);
                    post_json_to_ui(st.dump());
                }
                return 0;

            case WM_SYSCOMMAND:
                if ((wp & 0xFFF0) == SC_MINIMIZE && opts_.capture_preview_path.empty()) {
                    AppSettings s = copy_settings();
                    if (s.minimize_to_tray) {
                        hide_to_tray();
                        return 0;
                    }
                }
                break;

            case WM_SETTINGCHANGE:
                if (lp != 0 && _wcsicmp(reinterpret_cast<LPCWSTR>(lp), L"ImmersiveColorSet") == 0) {
                    apply_native_theme();
                    push_settings_to_ui();
                    last_tray_icon_key_.clear();
                    update_tray_visuals(true);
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

            case WM_APP_AUTO_INSTALL_READY:
                apply_staged_update();
                return 0;

            case WM_APP_UPDATE_NOTIFY: {
                std::string st, ver;
                {
                    std::lock_guard<std::mutex> lk(bridge_->mtx);
                    st = std::move(bridge_->pending_notify_status);
                    ver = std::move(bridge_->pending_notify_version);
                }
                show_update_balloon(st, ver);
                return 0;
            }

            case WM_APP_TRAY_SAMPLE:
                update_tray_visuals(false);
                return 0;

            case WM_APP_TRAY:
                if (lp == WM_LBUTTONUP || lp == WM_LBUTTONDBLCLK) {
                    restore_from_tray();
                } else if (lp == NIN_BALLOONUSERCLICK) {
                    restore_from_tray("settings", "sec-updates");
                } else if (lp == WM_RBUTTONUP || lp == WM_CONTEXTMENU) {
                    show_tray_menu();
                }
                return 0;

            case WM_COMMAND:
                switch (LOWORD(wp)) {
                    case IDM_TRAY_OPEN:
                        restore_from_tray();
                        return 0;
                    case IDM_TRAY_HARDWARE:
                        restore_from_tray("hardware");
                        return 0;
                    case IDM_TRAY_LOCKS:
                        restore_from_tray("locks");
                        return 0;
                    case IDM_TRAY_PORTS:
                        restore_from_tray("ports");
                        return 0;
                    case IDM_TRAY_SETTINGS:
                        restore_from_tray("settings");
                        return 0;
                    case IDM_TRAY_TOPMOST: {
                        AppSettings next;
                        {
                            std::lock_guard<std::mutex> lk(settings_mtx_);
                            settings_.always_on_top = !settings_.always_on_top;
                            next = settings_;
                        }
                        if (opts_.capture_preview_path.empty()) SaveSettingsToDisk(next);
                        apply_always_on_top();
                        push_settings_to_ui();
                        return 0;
                    }
                    case IDM_TRAY_ICON_LOGO:
                    case IDM_TRAY_ICON_BAR:
                    case IDM_TRAY_ICON_CPU_PCT:
                    case IDM_TRAY_ICON_RAM_PCT:
                    case IDM_TRAY_ICON_GPU_TEMP:
                    case IDM_TRAY_ICON_CPU_TEMP: {
                        const char* modes[] = {"logo", "cpu_bar", "cpu_pct", "ram_pct", "gpu_temp", "cpu_temp"};
                        int idx = static_cast<int>(LOWORD(wp) - IDM_TRAY_ICON_LOGO);
                        if (idx >= 0 && idx < 6) {
                            AppSettings next;
                            {
                                std::lock_guard<std::mutex> lk(settings_mtx_);
                                settings_.tray_icon_mode = modes[idx];
                                next = settings_;
                            }
                            if (opts_.capture_preview_path.empty()) SaveSettingsToDisk(next);
                            last_tray_icon_key_.clear();
                            sync_tray_timer();
                            update_tray_visuals(true);
                            push_settings_to_ui();
                        }
                        return 0;
                    }
                    case IDM_TRAY_QUIT:
                        save_window_placement();
                        really_quit_ = true;
                        DestroyWindow(hwnd);
                        return 0;
                }
                break;

            case WM_CLOSE: {
                AppSettings s = copy_settings();
                if (s.close_to_tray && !really_quit_ && opts_.capture_preview_path.empty()) {
                    save_window_placement();
                    hide_to_tray();
                    return 0;
                }
                save_window_placement();
                DestroyWindow(hwnd);
                return 0;
            }

            case WM_QUERYENDSESSION:
                save_window_placement();
                really_quit_ = true;
                return TRUE;

            case WM_TIMER:
                if (wp == IDT_CAPTURE_PREVIEW) {
                    KillTimer(hwnd, IDT_CAPTURE_PREVIEW);
                    capture_preview_and_close();
                    return 0;
                }
                if (wp == IDT_AUTO_UPDATE_CHECK) {
                    KillTimer(hwnd, IDT_AUTO_UPDATE_CHECK);
                    AppSettings s = copy_settings();
                    if (s.auto_check_updates && opts_.capture_preview_path.empty()) {
                        start_update_check(false);
                    }
                    return 0;
                }
                if (wp == IDT_PERIODIC_UPDATE_CHECK) {
                    AppSettings s = copy_settings();
                    if (s.auto_check_updates && opts_.capture_preview_path.empty()) {
                        start_update_check(false);
                    }
                    return 0;
                }
                if (wp == IDT_TRAY_TICK) {
                    AppSettings s = copy_settings();
                    if (tray_added_ && (s.tray_icon_mode != "logo" || s.tray_live_tooltip) &&
                        (hidden_in_tray_ || IsIconic(hwnd_))) {
                        enqueue_worker(R"({"action":"tray_sample"})");
                    }
                    return 0;
                }
                break;

            case WM_DESTROY:
                KillTimer(hwnd, IDT_CAPTURE_PREVIEW);
                KillTimer(hwnd, IDT_AUTO_UPDATE_CHECK);
                KillTimer(hwnd, IDT_PERIODIC_UPDATE_CHECK);
                KillTimer(hwnd, IDT_TRAY_TICK);
                remove_tray_icon();
                PostQuitMessage(0);
                return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void apply_native_theme() {
        if (!hwnd_) return;
        const AppSettings s = copy_settings();
        const bool is_dark = ResolveEffectiveTheme(s.theme) == "dark";
        BOOL dark = is_dark ? TRUE : FALSE;
        if (FAILED(DwmSetWindowAttribute(hwnd_, kDwmUseImmersiveDarkMode, &dark, sizeof(dark)))) {
            DwmSetWindowAttribute(hwnd_, kDwmUseImmersiveDarkModeLegacy, &dark, sizeof(dark));
        }

        // Preserve Windows 11 native rounded corners, crisp matched border, and drop shadow
        DWORD corner = kDwmCornerRound;
        DwmSetWindowAttribute(hwnd_, kDwmWindowCornerPreference, &corner, sizeof(corner));
        COLORREF border_col = is_dark ? RGB(46, 46, 56) : RGB(203, 208, 220);
        DwmSetWindowAttribute(hwnd_, kDwmBorderColor, &border_col, sizeof(border_col));
        MARGINS margins{0, 0, 1, 0};
        DwmExtendFrameIntoClientArea(hwnd_, &margins);

        HBRUSH new_brush = CreateSolidBrush(is_dark ? RGB(11, 11, 14) : RGB(255, 255, 255));
        if (new_brush) {
            SetClassLongPtrW(hwnd_, GCLP_HBRBACKGROUND, reinterpret_cast<LONG_PTR>(new_brush));
            if (bg_brush_) DeleteObject(bg_brush_);
            bg_brush_ = new_brush;
        }

        if (controller_) {
            ICoreWebView2Controller2* ctrl2 = nullptr;
            if (SUCCEEDED(controller_->QueryInterface(IID_PPV_ARGS(&ctrl2))) && ctrl2) {
                COREWEBVIEW2_COLOR bg =
                    is_dark ? COREWEBVIEW2_COLOR{255, 9, 9, 11}
                            : COREWEBVIEW2_COLOR{255, 245, 246, 248};
                ctrl2->put_DefaultBackgroundColor(bg);
                ctrl2->Release();
            }
        }

        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0,
                     SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    }

    void apply_always_on_top() {
        if (!hwnd_ || !opts_.capture_preview_path.empty()) return;
        const AppSettings s = copy_settings();
        SetWindowPos(hwnd_, s.always_on_top ? HWND_TOPMOST : HWND_NOTOPMOST,
                     0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }

    void update_native_labels() {
        if (!hwnd_) return;
        const AppSettings s = copy_settings();
        const NativeStrings str = GetNativeStrings(ResolveEffectiveLanguage(s.language));
        SetWindowTextW(hwnd_, str.window_title);
        update_tray_visuals(true);
    }

    void sync_tray_timer() {
        if (!hwnd_ || !opts_.capture_preview_path.empty()) return;
        const AppSettings s = copy_settings();
        const bool need_bg_tick = tray_added_ && (hidden_in_tray_ || IsIconic(hwnd_)) &&
                                  (s.tray_icon_mode != "logo");
        if (need_bg_tick) {
            SetTimer(hwnd_, IDT_TRAY_TICK, 2500, nullptr);
        } else {
            KillTimer(hwnd_, IDT_TRAY_TICK);
        }
    }

    void update_tray_visuals(bool force) {
        if (!hwnd_ || !tray_added_) return;
        const AppSettings s = copy_settings();
        const NativeStrings str = GetNativeStrings(ResolveEffectiveLanguage(s.language));

        TrayIconSample sample{};
        bool has_sample = false;
        bool has_dt = false;
        int dt_c = 0;
        {
            std::lock_guard<std::mutex> lk(bridge_->mtx);
            has_sample = bridge_->has_tray_sample;
            sample = bridge_->tray_sample;
            has_dt = bridge_->has_disk_temp;
            dt_c = bridge_->disk_temp_c;
        }

        // Build tooltip (keeps "ProcRay - мониторинг" prefix on line 1, strictly < 128 wchar)
        std::wstring tip = str.window_title;
        if (s.tray_live_tooltip && has_sample) {
            wchar_t extra[96]{};
            std::wstring gpu_part, disk_part, cpu_part;
            if (sample.has_cpu_temp) {
                wchar_t b[24]{};
                swprintf_s(b, L" %d\u00B0C", sample.cpu_temp_c);
                cpu_part = b;
            }
            if (sample.has_gpu_temp) {
                wchar_t b[24]{};
                swprintf_s(b, L" | GPU %d\u00B0C", sample.gpu_temp_c);
                gpu_part = b;
            }
            if (has_dt) {
                wchar_t b[24]{};
                swprintf_s(b, L" | Disk %d\u00B0C", dt_c);
                disk_part = b;
            }
            swprintf_s(extra, L"\nCPU %d%%%s | RAM %d%%%s%s",
                       sample.cpu_pct, cpu_part.c_str(), sample.ram_pct,
                       gpu_part.c_str(), disk_part.c_str());
            tip += extra;
            if (tip.size() >= 127) tip.resize(126);
        }

        const int icon_sz = GetSystemMetricsForDpi(SM_CXSMICON, get_dpi());
        const bool light_tb = IsTaskbarLightTheme();
        const std::string desired_key =
            (s.tray_icon_mode == "logo")
                ? std::string("logo")
                : BuildTrayIconKey(s.tray_icon_mode, sample, light_tb, icon_sz);

        const bool icon_changed = force || (desired_key != last_tray_icon_key_);
        const bool tip_changed = force || (tip != last_tray_tip_);
        if (!icon_changed && !tip_changed) return;

        NOTIFYICONDATAW mod = nid_;
        mod.uFlags = 0;

        if (icon_changed) {
            if (s.tray_icon_mode == "logo" || desired_key.empty()) {
                mod.hIcon = tray_icon_ ? tray_icon_ : LoadIconW(nullptr, IDI_APPLICATION);
                if (dynamic_tray_icon_) {
                    DestroyIcon(dynamic_tray_icon_);
                    dynamic_tray_icon_ = nullptr;
                }
            } else {
                HICON next_ico = RenderDynamicTrayIcon(s.tray_icon_mode, sample, light_tb, icon_sz);
                if (next_ico) {
                    if (dynamic_tray_icon_) DestroyIcon(dynamic_tray_icon_);
                    dynamic_tray_icon_ = next_ico;
                    mod.hIcon = dynamic_tray_icon_;
                } else {
                    mod.hIcon = tray_icon_ ? tray_icon_ : LoadIconW(nullptr, IDI_APPLICATION);
                }
            }
            nid_.hIcon = mod.hIcon;
            mod.uFlags |= NIF_ICON;
            last_tray_icon_key_ = desired_key;
        }

        if (tip_changed) {
            wcscpy_s(mod.szTip, tip.c_str());
            wcscpy_s(nid_.szTip, tip.c_str());
            mod.uFlags |= NIF_TIP;
            last_tray_tip_ = tip;
        }

        if (mod.uFlags != 0) {
            Shell_NotifyIconW(NIM_MODIFY, &mod);
        }
    }

    void sync_tray_icon() {
        if (!opts_.capture_preview_path.empty()) return;
        const AppSettings s = copy_settings();
        if (s.show_tray_icon || hidden_in_tray_) {
            if (!tray_added_) add_tray_icon();
            update_tray_visuals(false);
        } else {
            if (tray_added_) remove_tray_icon();
        }
        sync_tray_timer();
    }

    void save_window_placement() {
        if (!hwnd_ || !opts_.capture_preview_path.empty()) return;
        WINDOWPLACEMENT wp{};
        wp.length = sizeof(wp);
        if (!GetWindowPlacement(hwnd_, &wp)) return;

        AppSettings snapshot;
        {
            std::lock_guard<std::mutex> lk(settings_mtx_);
            if (!settings_.remember_window_bounds) return;
            const RECT& rc = wp.rcNormalPosition;
            int w = rc.right - rc.left;
            int h = rc.bottom - rc.top;
            if (w >= 900 && h >= 580) {
                settings_.has_window_bounds = true;
                settings_.window_x = rc.left;
                settings_.window_y = rc.top;
                settings_.window_w = w;
                settings_.window_h = h;
                settings_.window_maximized = (wp.showCmd == SW_SHOWMAXIMIZED);
            }
            snapshot = settings_;
        }
        SaveSettingsToDisk(snapshot);
    }

    void add_tray_icon() {
        if (!hwnd_ || tray_added_) return;
        const AppSettings s = copy_settings();
        const NativeStrings str = GetNativeStrings(ResolveEffectiveLanguage(s.language));
        nid_ = {};
        nid_.cbSize = sizeof(nid_);
        nid_.hWnd = hwnd_;
        nid_.uID = 1;
        nid_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
        nid_.uCallbackMessage = WM_APP_TRAY;
        nid_.hIcon = tray_icon_ ? tray_icon_ : LoadIconW(nullptr, IDI_APPLICATION);
        wcscpy_s(nid_.szTip, str.window_title);
        tray_added_ = Shell_NotifyIconW(NIM_ADD, &nid_) != FALSE;
        if (tray_added_) {
            last_tray_icon_key_.clear();
            update_tray_visuals(true);
            sync_tray_timer();
        }
    }

    void remove_tray_icon() {
        if (hwnd_) KillTimer(hwnd_, IDT_TRAY_TICK);
        if (!tray_added_) return;
        Shell_NotifyIconW(NIM_DELETE, &nid_);
        tray_added_ = false;
        last_tray_icon_key_.clear();
    }

    void hide_to_tray() {
        if (!hwnd_) return;
        hidden_in_tray_ = true;
        if (!tray_added_ && opts_.capture_preview_path.empty()) {
            add_tray_icon();
        }
        if (controller_) {
            controller_->put_IsVisible(FALSE);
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
        sync_tray_timer();
    }

    void restore_from_tray(const char* target_tab = nullptr, const char* scroll_sec = nullptr) {
        if (!hwnd_) return;
        hidden_in_tray_ = false;
        if (temp_tray_for_balloon_) {
            temp_tray_for_balloon_ = false;
        }
        if (controller_) {
            controller_->put_IsVisible(TRUE);
        }
        if (IsIconic(hwnd_)) {
            ShowWindow(hwnd_, SW_RESTORE);
        } else {
            ShowWindow(hwnd_, SW_SHOW);
        }
        SetForegroundWindow(hwnd_);
        resize_webview();
        sync_tray_icon();
        if (webview_) {
            JsonValue st = JsonValue::make_object();
            st.set("type", "window_state");
            st.set("minimized", false);
            st.set("maximized", IsZoomed(hwnd_) != FALSE);
            post_json_to_ui(st.dump());
            if (target_tab && *target_tab) {
                JsonValue tab_msg = JsonValue::make_object();
                tab_msg.set("type", "switch_tab");
                tab_msg.set("tab", target_tab);
                if (scroll_sec && *scroll_sec) {
                    tab_msg.set("scroll", scroll_sec);
                }
                post_json_to_ui(tab_msg.dump());
            }
        }
    }

    void show_update_balloon(const std::string& status, const std::string& version) {
        if (!hwnd_ || !opts_.capture_preview_path.empty() || version.empty()) return;
        const AppSettings s = copy_settings();
        if (!s.notify_updates) return;

        // Show OS tray notification only when app is backgrounded, minimized, or hidden in tray
        const bool is_bg = hidden_in_tray_ || IsIconic(hwnd_) || !IsWindowVisible(hwnd_) ||
                           (GetForegroundWindow() != hwnd_);
        if (!is_bg) return;

        const std::string key = status + ":" + version;
        if (key == last_balloon_key_) return;
        last_balloon_key_ = key;

        if (!tray_added_) {
            add_tray_icon();
            temp_tray_for_balloon_ = true;
        }
        if (!tray_added_) return;

        const NativeStrings str = GetNativeStrings(ResolveEffectiveLanguage(s.language));
        const std::wstring wver = Utf8ToWide(version);
        const bool is_ready = (status == "ready");

        NOTIFYICONDATAW b = nid_;
        b.uFlags = NIF_INFO;
        b.dwInfoFlags = NIIF_INFO | NIIF_RESPECT_QUIET_TIME;
        b.uTimeout = 10000;
        wcscpy_s(b.szInfoTitle, is_ready ? str.upd_ready_title : str.upd_avail_title);
        swprintf_s(b.szInfo, is_ready ? str.upd_ready_body : str.upd_avail_body, wver.c_str());
        Shell_NotifyIconW(NIM_MODIFY, &b);
    }

    void show_tray_menu() {
        HMENU menu = CreatePopupMenu();
        if (!menu) return;
        const AppSettings s = copy_settings();
        const NativeStrings str = GetNativeStrings(ResolveEffectiveLanguage(s.language));

        TrayIconSample sample{};
        bool has_sample = false;
        {
            std::lock_guard<std::mutex> lk(bridge_->mtx);
            has_sample = bridge_->has_tray_sample;
            sample = bridge_->tray_sample;
        }
        if (has_sample) {
            wchar_t hdr[128]{};
            if (sample.has_gpu_temp && sample.has_cpu_temp) {
                swprintf_s(hdr, L"CPU %d%% (%d\u00B0C) \u00B7 RAM %d%% \u00B7 GPU %d\u00B0C",
                           sample.cpu_pct, sample.cpu_temp_c, sample.ram_pct, sample.gpu_temp_c);
            } else if (sample.has_gpu_temp) {
                swprintf_s(hdr, L"CPU %d%% \u00B7 RAM %d%% \u00B7 GPU %d\u00B0C",
                           sample.cpu_pct, sample.ram_pct, sample.gpu_temp_c);
            } else {
                swprintf_s(hdr, L"CPU %d%% \u00B7 RAM %d%%", sample.cpu_pct, sample.ram_pct);
            }
            AppendMenuW(menu, MF_STRING | MF_GRAYED | MF_DISABLED, IDM_TRAY_STATUS, hdr);
            AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        }

        AppendMenuW(menu, MF_STRING, IDM_TRAY_OPEN, str.tray_open);
        SetMenuDefaultItem(menu, IDM_TRAY_OPEN, FALSE);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_HARDWARE, str.tray_hardware);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_LOCKS, str.tray_locks);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_PORTS, str.tray_ports);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_SETTINGS, str.tray_settings);
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);

        HMENU ico_menu = CreatePopupMenu();
        if (ico_menu) {
            AppendMenuW(ico_menu, MF_STRING, IDM_TRAY_ICON_LOGO, str.tray_icon_logo);
            AppendMenuW(ico_menu, MF_STRING, IDM_TRAY_ICON_BAR, str.tray_icon_bar);
            AppendMenuW(ico_menu, MF_STRING, IDM_TRAY_ICON_CPU_PCT, str.tray_icon_cpu_pct);
            AppendMenuW(ico_menu, MF_STRING, IDM_TRAY_ICON_RAM_PCT, str.tray_icon_ram_pct);
            AppendMenuW(ico_menu, MF_STRING, IDM_TRAY_ICON_GPU_TEMP, str.tray_icon_gpu_temp);
            AppendMenuW(ico_menu, MF_STRING, IDM_TRAY_ICON_CPU_TEMP, str.tray_icon_cpu_temp);
            UINT sel_id = IDM_TRAY_ICON_LOGO;
            if (s.tray_icon_mode == "cpu_bar") sel_id = IDM_TRAY_ICON_BAR;
            else if (s.tray_icon_mode == "cpu_pct") sel_id = IDM_TRAY_ICON_CPU_PCT;
            else if (s.tray_icon_mode == "ram_pct") sel_id = IDM_TRAY_ICON_RAM_PCT;
            else if (s.tray_icon_mode == "gpu_temp") sel_id = IDM_TRAY_ICON_GPU_TEMP;
            else if (s.tray_icon_mode == "cpu_temp") sel_id = IDM_TRAY_ICON_CPU_TEMP;
            CheckMenuRadioItem(ico_menu, IDM_TRAY_ICON_LOGO, IDM_TRAY_ICON_CPU_TEMP, sel_id, MF_BYCOMMAND);
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(ico_menu), str.tray_icon_menu);
        }

        AppendMenuW(menu, MF_STRING | (s.always_on_top ? MF_CHECKED : 0), IDM_TRAY_TOPMOST, str.tray_topmost);
        AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
        AppendMenuW(menu, MF_STRING, IDM_TRAY_QUIT, str.tray_quit);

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

    void push_settings_to_ui() {
        if (!webview_) return;
        const AppSettings s = copy_settings();
        JsonValue msg = JsonValue::make_object();
        msg.set("type", "settings_state");
        msg.set("settings", SettingsToJson(s, true));
        post_json_to_ui(msg.dump());
    }

    void flush_outbound() {
        std::queue<std::string> batch;
        {
            std::lock_guard<std::mutex> lk(bridge_->mtx);
            std::swap(batch, bridge_->outbound);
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

    void start_update_check(bool manual) {
        {
            std::lock_guard<std::mutex> lk(bridge_->update_mtx);
            if (bridge_->update_busy) return;
            bridge_->update_busy = true;
        }

        const bool auto_dl = copy_settings().auto_download_updates;
        auto bridge = bridge_;
        std::thread([bridge, manual, auto_dl]() {
            {
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "checking");
                st.set("manual", manual);
                bridge->enqueue_outbound(st.dump());
            }

            UpdateCheckResult res = CheckForUpdate(kProcRayVersion);
            if (!res.ok) {
                {
                    std::lock_guard<std::mutex> lk(bridge->update_mtx);
                    bridge->update_busy = false;
                }
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "error");
                st.set("error_code", res.error_code);
                st.set("error", res.error);
                st.set("manual", manual);
                bridge->enqueue_outbound(st.dump());
                return;
            }

            {
                std::lock_guard<std::mutex> lk(bridge->update_mtx);
                bridge->last_check = res;
            }

            if (!res.update_available) {
                {
                    std::lock_guard<std::mutex> lk(bridge->update_mtx);
                    bridge->update_busy = false;
                }
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "up_to_date");
                st.set("current_version", res.current_version);
                st.set("latest_version", res.latest_version);
                st.set("release_url", res.release_url);
                st.set("published_at", res.published_at);
                st.set("manual", manual);
                bridge->enqueue_outbound(st.dump());
                return;
            }

            {
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "available");
                st.set("current_version", res.current_version);
                st.set("latest_version", res.latest_version);
                st.set("release_name", res.release_name);
                st.set("release_notes", res.release_notes);
                st.set("release_url", res.release_url);
                st.set("published_at", res.published_at);
                st.set("asset_size", res.asset_size);
                st.set("has_checksum", !res.checksum_url.empty());
                st.set("manual", manual);
                bridge->enqueue_outbound(st.dump());
                if (!auto_dl) {
                    bridge->post_update_notify("available", res.latest_version);
                }
            }

            if (auto_dl && !res.download_url.empty()) {
                UpdateDownloadResult dl = DownloadAndVerifyUpdate(
                    res, [bridge](uint64_t done, uint64_t total) {
                        JsonValue p = JsonValue::make_object();
                        p.set("type", "update_state");
                        p.set("status", "downloading");
                        p.set("downloaded", done);
                        p.set("total", total);
                        bridge->enqueue_outbound(p.dump());
                    });

                std::lock_guard<std::mutex> lk(bridge->update_mtx);
                bridge->update_busy = false;
                if (dl.ok) {
                    bridge->staged_update_path = dl.staged_path;
                    JsonValue st = JsonValue::make_object();
                    st.set("type", "update_state");
                    st.set("status", "ready");
                    st.set("latest_version", res.latest_version);
                    st.set("release_url", res.release_url);
                    st.set("sha256_verified", dl.sha256_verified);
                    st.set("actual_sha256", dl.actual_sha256);
                    st.set("manual", manual);
                    bridge->enqueue_outbound(st.dump());
                    bridge->post_update_notify("ready", res.latest_version);
                } else {
                    JsonValue st = JsonValue::make_object();
                    st.set("type", "update_state");
                    st.set("status", "error");
                    st.set("error_code", dl.error_code);
                    st.set("error", dl.error);
                    st.set("manual", manual);
                    bridge->enqueue_outbound(st.dump());
                }
                return;
            }

            {
                std::lock_guard<std::mutex> lk(bridge->update_mtx);
                bridge->update_busy = false;
            }
        }).detach();
    }

    void start_update_download(bool auto_install) {
        UpdateCheckResult check{};
        {
            std::lock_guard<std::mutex> lk(bridge_->update_mtx);
            if (bridge_->update_busy) return;
            if (!bridge_->last_check.ok || !bridge_->last_check.update_available) {
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "error");
                st.set("error_code", "no_metadata");
                st.set("error", "No update metadata loaded. Check for updates first.");
                st.set("manual", true);
                post_json_to_ui(st.dump());
                return;
            }
            check = bridge_->last_check;
            bridge_->update_busy = true;
        }

        auto bridge = bridge_;
        std::thread([bridge, check, auto_install]() {
            {
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "downloading");
                st.set("downloaded", static_cast<uint64_t>(0));
                st.set("total", check.asset_size);
                bridge->enqueue_outbound(st.dump());
            }

            UpdateDownloadResult dl = DownloadAndVerifyUpdate(
                check, [bridge](uint64_t done, uint64_t total) {
                    JsonValue p = JsonValue::make_object();
                    p.set("type", "update_state");
                    p.set("status", "downloading");
                    p.set("downloaded", done);
                    p.set("total", total);
                    bridge->enqueue_outbound(p.dump());
                });

            {
                std::lock_guard<std::mutex> lk(bridge->update_mtx);
                bridge->update_busy = false;
                if (dl.ok) {
                    bridge->staged_update_path = dl.staged_path;
                }
            }

            if (!dl.ok) {
                JsonValue st = JsonValue::make_object();
                st.set("type", "update_state");
                st.set("status", "error");
                st.set("error_code", dl.error_code);
                st.set("error", dl.error);
                st.set("manual", true);
                bridge->enqueue_outbound(st.dump());
                return;
            }

            JsonValue st = JsonValue::make_object();
            st.set("type", "update_state");
            st.set("status", "ready");
            st.set("latest_version", check.latest_version);
            st.set("release_url", check.release_url);
            st.set("sha256_verified", dl.sha256_verified);
            st.set("actual_sha256", dl.actual_sha256);
            st.set("manual", true);
            bridge->enqueue_outbound(st.dump());

            if (auto_install) {
                bridge->post_auto_install_ready();
            }
        }).detach();
    }

    void apply_staged_update() {
        std::wstring staged;
        {
            std::lock_guard<std::mutex> lk(bridge_->update_mtx);
            staged = bridge_->staged_update_path;
        }
        if (staged.empty()) {
            JsonValue msg = JsonValue::make_object();
            msg.set("type", "toast");
            msg.set("ok", false);
            msg.set("code", "upd_no_staged");
            msg.set("message", "No downloaded update is ready to install.");
            post_json_to_ui(msg.dump());
            return;
        }

        save_window_placement();
        // Release single-instance mutex so the relaunched binary takes ownership immediately
        single_instance_mutex_.reset();

        UpdateApplyResult res = ApplyStagedUpdateAndRelaunch(staged, hidden_in_tray_);
        if (res.ok) {
            really_quit_ = true;
            DestroyWindow(hwnd_);
            return;
        }

        // Re-acquire single-instance mutex if update failed or UAC was cancelled
        if (opts_.capture_preview_path.empty()) {
            single_instance_mutex_.reset(
                CreateMutexW(nullptr, FALSE, L"Local\\Ring3Labs_ProcRay_SingleInstance"));
        }
        JsonValue st = JsonValue::make_object();
        st.set("type", "update_state");
        st.set("status", "error");
        st.set("error_code", res.error_code);
        st.set("error", res.error);
        st.set("manual", true);
        post_json_to_ui(st.dump());
    }

    void worker_loop() {
        ProcessScanner scanner;
        HardwareMonitor hw_monitor;
        IconCache icon_cache;
        scanner.capture_snapshot(); // Prime CPU baseline immediately
        hw_monitor.capture({});     // Prime PDH GPU/Disk & Network baselines

        auto build_hw_opts = [](const AppSettings& s, const std::string& tab) {
            const bool on_hw = (tab == "hardware");
            HardwareSampleOptions o{};
            const bool need_gpu_tray = (s.tray_icon_mode == "gpu_temp" || s.tray_live_tooltip);
            o.sample_gpu = s.hw_gpu && (on_hw || s.kpi_gpu || s.kpi_gpu_temp || need_gpu_tray);
            o.sample_disks = s.hw_disks && (on_hw || s.kpi_disk || s.kpi_disk_temp);
            o.sample_network = s.hw_network;
            o.sample_sensors = s.hw_sensors || s.kpi_cpu_temp || s.kpi_gpu_temp || s.kpi_disk_temp ||
                               s.tray_icon_mode == "gpu_temp" || s.tray_icon_mode == "cpu_temp" ||
                               s.tray_live_tooltip;
            return o;
        };

        auto publish_from_snap = [&](const SystemSnapshot& snap, const HardwareSnapshot& hw) {
            TrayIconSample ts{};
            ts.cpu_pct = static_cast<int>(std::lround(std::clamp(snap.total_cpu_percent, 0.0, 100.0)));
            ts.ram_pct = static_cast<int>(std::lround(std::clamp(snap.ram_percent, 0.0, 100.0)));
            if (!hw.gpus.empty() && hw.gpus[0].has_temp) {
                ts.has_gpu_temp = true;
                ts.gpu_temp_c = hw.gpus[0].temp_c;
            }
            if (hw.has_cpu_temp) {
                ts.has_cpu_temp = true;
                ts.cpu_temp_c = hw.cpu_temp_c;
                ts.cpu_temp_acpi = (hw.cpu_temp_source == "ACPI");
            }
            bool has_dt = false;
            int max_dt = 0;
            for (const auto& d : hw.disks) {
                if (d.has_temp && (!has_dt || d.temp_c > max_dt)) {
                    has_dt = true;
                    max_dt = d.temp_c;
                }
            }
            bridge_->publish_tray_sample(ts, has_dt, max_dt);
        };

        auto collect_new_icons = [&](const JsonValue& list_arr, bool include_icons) -> JsonValue {
            JsonValue icons = JsonValue::make_object();
            if (!include_icons || !list_arr.is_array()) return icons;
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
            const AppSettings cur_settings = copy_settings();

            if (action == "init") {
                icon_cache.reset_sent();
                const std::string init_tab =
                    !opts_.override_tab.empty() ? opts_.override_tab : cur_settings.default_tab;

                JsonValue msg = JsonValue::make_object();
                msg.set("type", "init");
                msg.set("version", kProcRayVersion);
                msg.set("exe_path", WideToUtf8(GetSelfExePath()));
                msg.set("is_elevated", IsProcessElevated());
                msg.set("privacy_default", cur_settings.privacy_mode || !opts_.capture_preview_path.empty());
                msg.set("preview_mode", !opts_.capture_preview_path.empty());
                msg.set("started_minimized", hidden_in_tray_);
                msg.set("is_maximized", hwnd_ && IsZoomed(hwnd_) != FALSE);
                msg.set("native_nc_drag", native_nc_drag_);
                msg.set("initial_tab", init_tab);
                msg.set("settings", SettingsToJson(cur_settings, true));
                bridge_->enqueue_outbound(msg.dump());

                auto snap = scanner.capture_snapshot();
                auto hw = hw_monitor.capture(build_hw_opts(cur_settings, init_tab));
                publish_from_snap(snap, hw);
                auto listen_ports = PortScanner::scan(0, true);
                JsonValue snap_json = ProcessScanner::snapshot_to_json(
                    snap, static_cast<size_t>(cur_settings.max_processes), "", cur_settings.default_sort);
                JsonValue new_icons = snap_json.find("processes")
                                          ? collect_new_icons(*snap_json.find("processes"),
                                                              cur_settings.show_process_icons)
                                          : JsonValue::make_object();
                JsonValue snap_msg = JsonValue::make_object();
                snap_msg.set("type", "snapshot");
                snap_msg.set("data", std::move(snap_json));
                snap_msg.set("hardware", HardwareMonitor::to_json(hw));
                snap_msg.set("listening_ports", static_cast<uint64_t>(listen_ports.size()));
                if (!new_icons.as_object().empty()) {
                    snap_msg.set("icons", std::move(new_icons));
                }
                bridge_->enqueue_outbound(snap_msg.dump());

                if (!opts_.capture_preview_path.empty() && opts_.preview_update) {
                    JsonValue up = JsonValue::make_object();
                    up.set("type", "update_state");
                    up.set("status", "available");
                    up.set("current_version", kProcRayVersion);
                    up.set("latest_version", "1.4.0");
                    up.set("release_name", "ProcRay v1.4.0");
                    up.set("release_notes",
                           "<!-- lang:en -->### What's New\n- Prominent GPU & Disk temperature badges\n- Localized auto-updater with desktop notifications<!-- /lang:en -->\n"
                           "<!-- lang:ru -->### Что нового\n- Наглядные датчики температуры GPU и дисков\n- Полный перевод автообновления и уведомления в окне/трее<!-- /lang:ru -->");
                    up.set("release_url", "https://github.com/ring3labs/procray/releases");
                    up.set("asset_size", static_cast<uint64_t>(974848));
                    up.set("has_checksum", true);
                    up.set("manual", false);
                    bridge_->enqueue_outbound(up.dump());
                }
            } else if (action == "snapshot") {
                std::string filter = req.get_string("filter");
                std::string sort_by = req.get_string("sort_by", cur_settings.default_sort);
                std::string tab = req.get_string("tab", "processes");
                size_t limit = static_cast<size_t>(
                    std::clamp<int64_t>(req.get_int("limit", cur_settings.max_processes), 20, 500));
                auto snap = scanner.capture_snapshot();
                auto hw = hw_monitor.capture(build_hw_opts(cur_settings, tab));
                publish_from_snap(snap, hw);
                auto listen_ports = PortScanner::scan(0, true);
                JsonValue snap_json = ProcessScanner::snapshot_to_json(snap, limit, filter, sort_by);
                JsonValue new_icons = snap_json.find("processes")
                                          ? collect_new_icons(*snap_json.find("processes"),
                                                              cur_settings.show_process_icons)
                                          : JsonValue::make_object();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "snapshot");
                msg.set("data", std::move(snap_json));
                msg.set("hardware", HardwareMonitor::to_json(hw));
                msg.set("listening_ports", static_cast<uint64_t>(listen_ports.size()));
                if (!new_icons.as_object().empty()) {
                    msg.set("icons", std::move(new_icons));
                }
                bridge_->enqueue_outbound(msg.dump());
            } else if (action == "tray_sample") {
                HardwareSampleOptions o{};
                o.sample_gpu = cur_settings.hw_gpu &&
                               (cur_settings.tray_icon_mode == "gpu_temp" || cur_settings.tray_live_tooltip);
                o.sample_disks = false;
                o.sample_network = false;
                o.sample_sensors = (cur_settings.tray_icon_mode == "gpu_temp" ||
                                    cur_settings.tray_icon_mode == "cpu_temp" ||
                                    cur_settings.tray_live_tooltip);
                auto snap = scanner.capture_snapshot();
                auto hw = hw_monitor.capture(o);
                publish_from_snap(snap, hw);
            } else if (action == "ports") {
                int64_t port_i = req.get_int("port", 0);
                uint16_t port = (port_i > 0 && port_i <= 65535) ? static_cast<uint16_t>(port_i) : 0;
                bool listen_only = req.get_bool("listening_only", false);
                auto entries = PortScanner::scan(port, listen_only);
                JsonValue pjson = PortScanner::to_json(entries);
                JsonValue new_icons = pjson.find("ports")
                                          ? collect_new_icons(*pjson.find("ports"),
                                                              cur_settings.show_process_icons)
                                          : JsonValue::make_object();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "ports");
                msg.set("data", std::move(pjson));
                if (!new_icons.as_object().empty()) {
                    msg.set("icons", std::move(new_icons));
                }
                bridge_->enqueue_outbound(msg.dump());
            } else if (action == "locks") {
                std::wstring path = Utf8ToWide(req.get_string("path"));
                auto res = LockScanner::scan(path);
                JsonValue ljson = LockScanner::to_json(res);
                JsonValue new_icons = ljson.find("holders")
                                          ? collect_new_icons(*ljson.find("holders"),
                                                              cur_settings.show_process_icons)
                                          : JsonValue::make_object();
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "locks");
                msg.set("data", std::move(ljson));
                if (!new_icons.as_object().empty()) {
                    msg.set("icons", std::move(new_icons));
                }
                bridge_->enqueue_outbound(msg.dump());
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
                bridge_->enqueue_outbound(msg.dump());
            } else if (action == "kill") {
                DWORD pid = static_cast<DWORD>(std::max<int64_t>(0, req.get_int("pid", 0)));
                auto res = scanner.terminate_process(pid);
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "kill_result");
                msg.set("data", ProcessScanner::kill_result_to_json(res));
                bridge_->enqueue_outbound(msg.dump());
            } else if (action == "reveal") {
                std::wstring path = Utf8ToWide(req.get_string("path"));
                bool ok = RevealInExplorer(path);
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "toast");
                msg.set("ok", ok);
                msg.set("code", ok ? "revealed" : "reveal_failed");
                msg.set("message", ok ? "Opened in File Explorer." : "File path not accessible.");
                bridge_->enqueue_outbound(msg.dump());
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
        if (action == "win_minimize") {
            PostMessageW(hwnd_, WM_SYSCOMMAND, SC_MINIMIZE, 0);
            return;
        }
        if (action == "win_toggle_maximize") {
            ShowWindow(hwnd_, IsZoomed(hwnd_) ? SW_RESTORE : SW_MAXIMIZE);
            return;
        }
        if (action == "win_close") {
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        }
        if (action == "win_drag") {
            ReleaseCapture();
            SendMessageW(hwnd_, WM_NCLBUTTONDOWN, HTCAPTION, 0);
            return;
        }

        if (action == "update_settings") {
            const JsonValue* patch = req.find("patch");
            if (!patch || !patch->is_object()) return;

            bool prev_autostart = false;
            bool prev_start_min = false;
            AppSettings next;
            {
                std::lock_guard<std::mutex> lk(settings_mtx_);
                prev_autostart = settings_.autostart;
                prev_start_min = settings_.start_minimized;
                ApplyJsonPatchToSettings(settings_, *patch);
                next = settings_;
            }

            if (opts_.capture_preview_path.empty()) {
                if (next.autostart != prev_autostart ||
                    (next.autostart && next.start_minimized != prev_start_min)) {
                    std::string reg_err;
                    if (!ApplyAutostartRegistry(next.autostart, next.start_minimized, reg_err)) {
                        AutostartStatus actual = QueryAutostartStatus();
                        {
                            std::lock_guard<std::mutex> lk(settings_mtx_);
                            settings_.autostart = actual.enabled && !actual.disabled_by_windows;
                            next = settings_;
                        }
                        JsonValue toast = JsonValue::make_object();
                        toast.set("type", "toast");
                        toast.set("ok", false);
                        toast.set("message", reg_err);
                        post_json_to_ui(toast.dump());
                    }
                }
                SaveSettingsToDisk(next);
            }

            apply_native_theme();
            apply_always_on_top();
            sync_tray_icon();
            update_native_labels();
            push_settings_to_ui();
            return;
        }

        if (action == "reset_settings") {
            AppSettings def = DefaultSettings();
            if (opts_.capture_preview_path.empty()) {
                std::string reg_err;
                ApplyAutostartRegistry(false, false, reg_err);
                SaveSettingsToDisk(def);
            }
            {
                std::lock_guard<std::mutex> lk(settings_mtx_);
                settings_ = def;
            }
            apply_native_theme();
            apply_always_on_top();
            sync_tray_icon();
            update_native_labels();
            push_settings_to_ui();

            JsonValue toast = JsonValue::make_object();
            toast.set("type", "toast");
            toast.set("ok", true);
            toast.set("code", "settings_reset");
            toast.set("message", "Settings restored to defaults.");
            post_json_to_ui(toast.dump());
            return;
        }

        if (action == "open_settings_dir") {
            std::wstring settings_file = GetSettingsFilePath();
            if (!RevealInExplorer(settings_file)) {
                std::wstring dir = GetAppDataDir();
                ShellExecuteW(hwnd_, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            return;
        }

        if (action == "open_url") {
            std::string url = req.get_string("url");
            if (IsAllowedExternalUrl(url)) {
                std::wstring wurl = Utf8ToWide(url);
                ShellExecuteW(hwnd_, L"open", wurl.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
            }
            return;
        }

        if (action == "check_update") {
            start_update_check(req.get_bool("manual", true));
            return;
        }

        if (action == "download_update") {
            start_update_download(req.get_bool("auto_install", false));
            return;
        }

        if (action == "install_update") {
            apply_staged_update();
            return;
        }

        if (action == "elevate") {
            if (IsProcessElevated()) return;
            save_window_placement();
            single_instance_mutex_.reset();
            std::wstring self = GetSelfExePath();
            auto res = reinterpret_cast<intptr_t>(
                ShellExecuteW(hwnd_, L"runas", self.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
            if (res > 32) {
                really_quit_ = true;
                DestroyWindow(hwnd_);
            } else {
                if (opts_.capture_preview_path.empty()) {
                    single_instance_mutex_.reset(
                        CreateMutexW(nullptr, FALSE, L"Local\\Ring3Labs_ProcRay_SingleInstance"));
                }
                JsonValue msg = JsonValue::make_object();
                msg.set("type", "toast");
                msg.set("ok", false);
                msg.set("code", "elevate_cancelled");
                msg.set("message", "Administrator elevation was cancelled.");
                post_json_to_ui(msg.dump());
            }
            return;
        }

        if (action == "pick_file" || action == "pick_folder") {
            const AppSettings s = copy_settings();
            const NativeStrings str = GetNativeStrings(ResolveEffectiveLanguage(s.language));
            const bool is_folder = (action == "pick_folder");
            std::wstring picked =
                ShowNativePicker(hwnd_, is_folder, is_folder ? str.pick_folder_title : str.pick_file_title);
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
                    really_quit_ = true;
                    PostMessageW(hwnd_, WM_CLOSE, 0, 0);
                    return;
                }

                auto* ctrl_handler = new ControllerCompletedHandler(
                    [this](HRESULT chr, ICoreWebView2Controller* ctrl) {
                        if (FAILED(chr) || !ctrl) {
                            exit_code_ = 1;
                            really_quit_ = true;
                            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
                            return;
                        }
                        controller_ = ctrl;
                        controller_->AddRef();
                        controller_->get_CoreWebView2(&webview_);

                        apply_native_theme();
                        if (hidden_in_tray_) {
                            controller_->put_IsVisible(FALSE);
                        }

                        if (webview_) {
                            ICoreWebView2Settings* settings = nullptr;
                            if (SUCCEEDED(webview_->get_Settings(&settings)) && settings) {
                                settings->put_IsStatusBarEnabled(FALSE);
                                settings->put_AreDefaultContextMenusEnabled(FALSE);
                                settings->put_IsZoomControlEnabled(FALSE);
                                ICoreWebView2Settings9* settings9 = nullptr;
                                if (SUCCEEDED(settings->QueryInterface(IID_PPV_ARGS(&settings9))) &&
                                    settings9) {
                                    if (SUCCEEDED(settings9->put_IsNonClientRegionSupportEnabled(TRUE))) {
                                        native_nc_drag_ = true;
                                    }
                                    settings9->Release();
                                }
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
            really_quit_ = true;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
        }
    }

    void capture_preview_and_close() {
        if (!webview_ || opts_.capture_preview_path.empty()) {
            exit_code_ = 1;
            really_quit_ = true;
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
            really_quit_ = true;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        }

        auto* handler = new CaptureCompletedHandler([this, stream](HRESULT cap_hr) {
            stream->Commit(STGC_DEFAULT);
            stream->Release();
            exit_code_ = SUCCEEDED(cap_hr) ? 0 : 1;
            really_quit_ = true;
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
        });
        hr = webview_->CapturePreview(COREWEBVIEW2_CAPTURE_PREVIEW_IMAGE_FORMAT_PNG, stream, handler);
        handler->Release();
        if (FAILED(hr)) {
            stream->Release();
            exit_code_ = 1;
            really_quit_ = true;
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
