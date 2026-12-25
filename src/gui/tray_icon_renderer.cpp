#include "gui/tray_icon_renderer.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <vector>

namespace procray {

namespace {

constexpr wchar_t kPersonalizeKey[] =
    L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize";

struct Rgb {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};

inline uint32_t PackBgra(uint8_t r, uint8_t g, uint8_t b, uint8_t a) noexcept {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
}

inline uint32_t BlendPixel(uint32_t dst, Rgb src, float src_a) noexcept {
    src_a = std::clamp(src_a, 0.0f, 1.0f);
    if (src_a <= 0.001f) return dst;
    float da = static_cast<float>((dst >> 24) & 0xFF) / 255.0f;
    float dr = static_cast<float>((dst >> 16) & 0xFF);
    float dg = static_cast<float>((dst >> 8) & 0xFF);
    float db = static_cast<float>(dst & 0xFF);

    float out_a = src_a + da * (1.0f - src_a);
    if (out_a <= 0.001f) return 0;

    float r = (src.r * src_a + dr * da * (1.0f - src_a)) / out_a;
    float g = (src.g * src_a + dg * da * (1.0f - src_a)) / out_a;
    float b = (src.b * src_a + db * da * (1.0f - src_a)) / out_a;
    return PackBgra(static_cast<uint8_t>(std::clamp(r, 0.0f, 255.0f)),
                    static_cast<uint8_t>(std::clamp(g, 0.0f, 255.0f)),
                    static_cast<uint8_t>(std::clamp(b, 0.0f, 255.0f)),
                    static_cast<uint8_t>(std::clamp(out_a * 255.0f, 0.0f, 255.0f)));
}

float RoundedRectCoverage(float px, float py, float w, float h, float radius) noexcept {
    float hx = w * 0.5f;
    float hy = h * 0.5f;
    float cx = px - hx;
    float cy = py - hy;
    float qx = std::fabs(cx) - (hx - radius);
    float qy = std::fabs(cy) - (hy - radius);
    float ox = std::max(qx, 0.0f);
    float oy = std::max(qy, 0.0f);
    float dist = std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - radius;
    return std::clamp(0.5f - dist, 0.0f, 1.0f);
}

Rgb AccentForPct(int pct, bool light_taskbar) {
    if (pct >= 85) return light_taskbar ? Rgb{224, 62, 0} : Rgb{255, 77, 0};
    if (pct >= 65) return light_taskbar ? Rgb{217, 119, 6} : Rgb{245, 158, 11};
    return light_taskbar ? Rgb{5, 150, 105} : Rgb{16, 185, 129};
}

Rgb AccentForTemp(int temp_c, bool light_taskbar) {
    if (temp_c >= 82) return light_taskbar ? Rgb{224, 62, 0} : Rgb{255, 77, 0};
    if (temp_c >= 68) return light_taskbar ? Rgb{217, 119, 6} : Rgb{245, 158, 11};
    return light_taskbar ? Rgb{5, 150, 105} : Rgb{16, 185, 129};
}

void DrawRoundedChip(uint32_t* pixels, int size, bool light_taskbar, Rgb border_tint) {
    const float w = static_cast<float>(size);
    const float h = static_cast<float>(size);
    const float radius = std::max(2.5f, w * 0.22f);
    const Rgb bg = light_taskbar ? Rgb{248, 250, 252} : Rgb{20, 20, 27};

    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float cov_out = RoundedRectCoverage(x + 0.5f, y + 0.5f, w, h, radius);
            if (cov_out <= 0.001f) {
                pixels[y * size + x] = 0;
                continue;
            }
            float cov_in = RoundedRectCoverage(x + 0.5f - 1.0f, y + 0.5f - 1.0f,
                                               w - 2.0f, h - 2.0f, std::max(1.5f, radius - 1.0f));
            uint32_t col = PackBgra(border_tint.r, border_tint.g, border_tint.b,
                                    static_cast<uint8_t>(std::clamp(cov_out * 225.0f, 0.0f, 255.0f)));
            if (cov_in > 0.001f) {
                col = BlendPixel(col, bg, cov_in);
            }
            pixels[y * size + x] = col;
        }
    }
}

void DrawCenteredTextOverlay(uint32_t* pixels, int size, const wchar_t* text, Rgb fg,
                             int top_offset, int bottom_reserve) {
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = size;
    bi.bmiHeader.biHeight = -size; // top-down
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    void* mask_bits = nullptr;
    HDC mem = CreateCompatibleDC(nullptr);
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &mask_bits, nullptr, 0);
    if (!bmp || !mask_bits) {
        if (bmp) DeleteObject(bmp);
        if (mem) DeleteDC(mem);
        return;
    }

    HGDIOBJ old_bmp = SelectObject(mem, bmp);
    RECT rc{0, top_offset, size, size - bottom_reserve};
    FillRect(mem, &rc, static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));

    const int len = static_cast<int>(std::wcslen(text));
    const int avail_h = std::max(8, size - top_offset - bottom_reserve);
    int font_px = (len >= 3) ? std::max(8, static_cast<int>(size * 0.44f))
                             : std::max(10, static_cast<int>(avail_h * 0.78f));

    HFONT font = CreateFontW(-font_px, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                             DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                             ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HGDIOBJ old_font = SelectObject(mem, font);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, RGB(255, 255, 255));
    DrawTextW(mem, text, len, &rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);

    const auto* src = static_cast<const uint32_t*>(mask_bits);
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            uint32_t s = src[y * size + x];
            uint8_t lum = static_cast<uint8_t>(std::max({(s >> 16) & 0xFFu, (s >> 8) & 0xFFu, s & 0xFFu}));
            if (lum > 18) {
                float a = std::clamp(static_cast<float>(lum) / 215.0f, 0.0f, 1.0f);
                pixels[y * size + x] = BlendPixel(pixels[y * size + x], fg, a);
            }
        }
    }

    SelectObject(mem, old_font);
    DeleteObject(font);
    SelectObject(mem, old_bmp);
    DeleteObject(bmp);
    DeleteDC(mem);
}

void DrawBottomAccentBar(uint32_t* pixels, int size, int fill_pct, Rgb accent, bool light_taskbar) {
    const int bar_h = std::max(2, size / 7);
    const int y0 = size - bar_h - 1;
    const int x0 = 2;
    const int x1 = size - 2;
    const int span = std::max(1, x1 - x0);
    const int fill_w = std::clamp(static_cast<int>(std::lround((span * std::clamp(fill_pct, 0, 100)) / 100.0)),
                                  fill_pct > 0 ? 1 : 0, span);
    const Rgb track = light_taskbar ? Rgb{203, 213, 225} : Rgb{46, 46, 58};

    for (int y = y0; y < y0 + bar_h && y < size; ++y) {
        for (int x = x0; x < x1 && x < size; ++x) {
            const Rgb c = (x < x0 + fill_w) ? accent : track;
            pixels[y * size + x] = BlendPixel(pixels[y * size + x], c, 0.96f);
        }
    }
}

HICON CreateHiconFromPixels(const uint32_t* pixels, int size) {
    BITMAPV5HEADER bi{};
    bi.bV5Size = sizeof(bi);
    bi.bV5Width = size;
    bi.bV5Height = -size; // top-down
    bi.bV5Planes = 1;
    bi.bV5BitCount = 32;
    bi.bV5Compression = BI_BITFIELDS;
    bi.bV5RedMask = 0x00FF0000;
    bi.bV5GreenMask = 0x0000FF00;
    bi.bV5BlueMask = 0x000000FF;
    bi.bV5AlphaMask = 0xFF000000;

    void* bits = nullptr;
    HDC hdc = GetDC(nullptr);
    HBITMAP color_bmp = CreateDIBSection(hdc, reinterpret_cast<BITMAPINFO*>(&bi),
                                         DIB_RGB_COLORS, &bits, nullptr, 0);
    ReleaseDC(nullptr, hdc);
    if (!color_bmp || !bits) {
        if (color_bmp) DeleteObject(color_bmp);
        return nullptr;
    }

    std::memcpy(bits, pixels, static_cast<size_t>(size) * static_cast<size_t>(size) * sizeof(uint32_t));
    HBITMAP mask_bmp = CreateBitmap(size, size, 1, 1, nullptr);

    ICONINFO ii{};
    ii.fIcon = TRUE;
    ii.hbmColor = color_bmp;
    ii.hbmMask = mask_bmp;
    HICON hicon = CreateIconIndirect(&ii);

    if (mask_bmp) DeleteObject(mask_bmp);
    DeleteObject(color_bmp);
    return hicon;
}

} // namespace

bool IsTaskbarLightTheme() {
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, kPersonalizeKey, 0, KEY_QUERY_VALUE, &hkey) != ERROR_SUCCESS) {
        return false;
    }
    DWORD val = 0, type = 0, size = sizeof(val);
    LSTATUS st = RegQueryValueExW(hkey, L"SystemUsesLightTheme", nullptr, &type,
                                  reinterpret_cast<LPBYTE>(&val), &size);
    if (st != ERROR_SUCCESS || type != REG_DWORD) {
        size = sizeof(val);
        st = RegQueryValueExW(hkey, L"AppsUseLightTheme", nullptr, &type,
                              reinterpret_cast<LPBYTE>(&val), &size);
    }
    RegCloseKey(hkey);
    return (st == ERROR_SUCCESS && type == REG_DWORD && val != 0);
}

std::string BuildTrayIconKey(const std::string& mode, const TrayIconSample& sample,
                             bool light_taskbar, int icon_size) {
    if (mode.empty() || mode == "logo") return {};
    char buf[96];
    if (mode == "cpu_bar") {
        std::snprintf(buf, sizeof(buf), "bar:%d:%d:%d", sample.cpu_pct, light_taskbar ? 1 : 0, icon_size);
    } else if (mode == "cpu_pct") {
        std::snprintf(buf, sizeof(buf), "cpup:%d:%d:%d", sample.cpu_pct, light_taskbar ? 1 : 0, icon_size);
    } else if (mode == "ram_pct") {
        std::snprintf(buf, sizeof(buf), "ramp:%d:%d:%d", sample.ram_pct, light_taskbar ? 1 : 0, icon_size);
    } else if (mode == "gpu_temp") {
        std::snprintf(buf, sizeof(buf), "gput:%d:%d:%d:%d", sample.has_gpu_temp ? 1 : 0,
                      sample.gpu_temp_c, light_taskbar ? 1 : 0, icon_size);
    } else if (mode == "cpu_temp") {
        std::snprintf(buf, sizeof(buf), "cput:%d:%d:%d:%d:%d", sample.has_cpu_temp ? 1 : 0,
                      sample.cpu_temp_c, sample.cpu_temp_acpi ? 1 : 0, light_taskbar ? 1 : 0, icon_size);
    } else {
        return {};
    }
    return buf;
}

HICON RenderDynamicTrayIcon(const std::string& mode, const TrayIconSample& sample,
                            bool light_taskbar, int icon_size) {
    if (mode.empty() || mode == "logo") return nullptr;
    const int size = std::clamp(icon_size, 16, 48);
    std::vector<uint32_t> pixels(static_cast<size_t>(size) * static_cast<size_t>(size), 0);

    if (mode == "cpu_bar") {
        const int pct = std::clamp(sample.cpu_pct, 0, 100);
        const Rgb accent = AccentForPct(pct, light_taskbar);
        DrawRoundedChip(pixels.data(), size, light_taskbar, accent);

        const int pad = std::max(3, size / 5);
        const int inner_h = std::max(2, size - pad * 2);
        const int fill_h = std::clamp(static_cast<int>(std::lround((inner_h * pct) / 100.0)),
                                      pct > 0 ? 1 : 0, inner_h);
        const Rgb track = light_taskbar ? Rgb{203, 213, 225} : Rgb{46, 46, 58};
        for (int y = pad; y < size - pad; ++y) {
            const bool active = (y >= (size - pad - fill_h));
            const Rgb c = active ? accent : track;
            for (int x = pad; x < size - pad; ++x) {
                pixels[y * size + x] = BlendPixel(pixels[y * size + x], c, active ? 1.0f : 0.7f);
            }
        }
        return CreateHiconFromPixels(pixels.data(), size);
    }

    wchar_t label[16] = L"--";
    Rgb accent = light_taskbar ? Rgb{75, 85, 99} : Rgb{161, 161, 170};
    Rgb text_fg = light_taskbar ? Rgb{17, 17, 21} : Rgb{250, 250, 250};
    int bar_pct = 0;

    if (mode == "cpu_pct") {
        const int pct = std::clamp(sample.cpu_pct, 0, 99);
        swprintf_s(label, L"%d", pct);
        accent = AccentForPct(sample.cpu_pct, light_taskbar);
        bar_pct = std::clamp(sample.cpu_pct, 0, 100);
    } else if (mode == "ram_pct") {
        const int pct = std::clamp(sample.ram_pct, 0, 99);
        swprintf_s(label, L"%d", pct);
        accent = light_taskbar ? Rgb{2, 132, 199} : Rgb{56, 189, 248};
        bar_pct = std::clamp(sample.ram_pct, 0, 100);
    } else if (mode == "gpu_temp") {
        if (sample.has_gpu_temp) {
            const int tc = std::clamp(sample.gpu_temp_c, 0, 125);
            swprintf_s(label, L"%d", tc);
            accent = AccentForTemp(tc, light_taskbar);
            text_fg = accent;
            bar_pct = std::clamp(tc, 0, 100);
        }
    } else if (mode == "cpu_temp") {
        if (sample.has_cpu_temp) {
            const int tc = std::clamp(sample.cpu_temp_c, 0, 125);
            swprintf_s(label, L"%d", tc);
            accent = sample.cpu_temp_acpi
                         ? (light_taskbar ? Rgb{75, 85, 99} : Rgb{148, 163, 184})
                         : AccentForTemp(tc, light_taskbar);
            text_fg = accent;
            bar_pct = std::clamp(tc, 0, 100);
        }
    } else {
        return nullptr;
    }

    DrawRoundedChip(pixels.data(), size, light_taskbar, accent);
    const int bar_h = std::max(2, size / 7) + 1;
    DrawBottomAccentBar(pixels.data(), size, bar_pct, accent, light_taskbar);
    DrawCenteredTextOverlay(pixels.data(), size, label, text_fg, 1, bar_h);
    return CreateHiconFromPixels(pixels.data(), size);
}

} // namespace procray
