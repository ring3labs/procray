#include "core/icon_cache.hpp"

#include <objbase.h>
#include <shellapi.h>
#include <wincodec.h>

#include <cstdint>
#include <vector>

namespace procray {

namespace {

std::string Base64Encode(const uint8_t* data, size_t len) {
    static constexpr char kTbl[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve(((len + 2) / 3) * 4);
    size_t i = 0;
    while (i + 3 <= len) {
        uint32_t n = (static_cast<uint32_t>(data[i]) << 16) |
                     (static_cast<uint32_t>(data[i + 1]) << 8) |
                     static_cast<uint32_t>(data[i + 2]);
        out.push_back(kTbl[(n >> 18) & 63]);
        out.push_back(kTbl[(n >> 12) & 63]);
        out.push_back(kTbl[(n >> 6) & 63]);
        out.push_back(kTbl[n & 63]);
        i += 3;
    }
    if (i < len) {
        uint32_t n = static_cast<uint32_t>(data[i]) << 16;
        if (i + 1 < len) n |= static_cast<uint32_t>(data[i + 1]) << 8;
        out.push_back(kTbl[(n >> 18) & 63]);
        out.push_back(kTbl[(n >> 12) & 63]);
        out.push_back((i + 1 < len) ? kTbl[(n >> 6) & 63] : '=');
        out.push_back('=');
    }
    return out;
}

} // namespace

IconCache::~IconCache() {
    if (factory_) {
        static_cast<IWICImagingFactory*>(factory_)->Release();
        factory_ = nullptr;
    }
    if (com_initialized_) {
        CoUninitialize();
        com_initialized_ = false;
    }
}

void IconCache::ensure_factory() {
    if (factory_) return;
    HRESULT hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (SUCCEEDED(hr)) {
        com_initialized_ = true;
    }
    IWICImagingFactory* f = nullptr;
    if (SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                   IID_PPV_ARGS(&f))) && f) {
        factory_ = f;
    }
}

std::string IconCache::extract_png_data_uri(const std::wstring& exe_path) {
    if (exe_path.empty()) return {};
    ensure_factory();
    auto* factory = static_cast<IWICImagingFactory*>(factory_);
    if (!factory) return {};

    SHFILEINFOW sfi{};
    if (!SHGetFileInfoW(exe_path.c_str(), 0, &sfi, sizeof(sfi),
                        SHGFI_ICON | SHGFI_SMALLICON) || !sfi.hIcon) {
        return {};
    }

    IWICBitmap* wic_bmp = nullptr;
    HRESULT hr = factory->CreateBitmapFromHICON(sfi.hIcon, &wic_bmp);
    DestroyIcon(sfi.hIcon);
    if (FAILED(hr) || !wic_bmp) return {};

    IStream* mem_stream = nullptr;
    hr = CreateStreamOnHGlobal(nullptr, TRUE, &mem_stream);
    if (FAILED(hr) || !mem_stream) {
        wic_bmp->Release();
        return {};
    }

    IWICBitmapEncoder* encoder = nullptr;
    IWICBitmapFrameEncode* frame = nullptr;
    std::string result;

    if (SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) && encoder &&
        SUCCEEDED(encoder->Initialize(mem_stream, WICBitmapEncoderNoCache)) &&
        SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && frame &&
        SUCCEEDED(frame->Initialize(nullptr)) &&
        SUCCEEDED(frame->WriteSource(wic_bmp, nullptr)) &&
        SUCCEEDED(frame->Commit()) &&
        SUCCEEDED(encoder->Commit())) {
        HGLOBAL hglob = nullptr;
        if (SUCCEEDED(GetHGlobalFromStream(mem_stream, &hglob)) && hglob) {
            STATSTG st{};
            if (SUCCEEDED(mem_stream->Stat(&st, STATFLAG_NONAME)) && st.cbSize.QuadPart > 0 &&
                st.cbSize.QuadPart < 65536) {
                const auto* bytes = static_cast<const uint8_t*>(GlobalLock(hglob));
                if (bytes) {
                    result = "data:image/png;base64," +
                             Base64Encode(bytes, static_cast<size_t>(st.cbSize.QuadPart));
                    GlobalUnlock(hglob);
                }
            }
        }
    }

    if (frame) frame->Release();
    if (encoder) encoder->Release();
    mem_stream->Release();
    wic_bmp->Release();
    return result;
}

const std::string& IconCache::get_or_extract(const std::string& exe_path_utf8) {
    if (exe_path_utf8.empty()) return empty_;
    const std::string key = ToLowerAscii(exe_path_utf8);
    if (auto it = cache_.find(key); it != cache_.end()) {
        return it->second;
    }
    if (cache_.size() >= kMaxCachedIcons) {
        return empty_;
    }
    std::string uri = extract_png_data_uri(Utf8ToWide(exe_path_utf8));
    auto [it, _] = cache_.emplace(key, std::move(uri));
    return it->second;
}

bool IconCache::mark_unsent(const std::string& exe_path_utf8) {
    if (exe_path_utf8.empty()) return false;
    const std::string key = ToLowerAscii(exe_path_utf8);
    auto it = cache_.find(key);
    if (it == cache_.end() || it->second.empty()) return false;
    return sent_keys_.insert(key).second;
}

} // namespace procray
