#pragma once

#include "core/win_utils.hpp"

#include <string>
#include <unordered_map>
#include <unordered_set>

namespace procray {

class IconCache {
public:
    IconCache() = default;
    ~IconCache();

    IconCache(const IconCache&) = delete;
    IconCache& operator=(const IconCache&) = delete;

    // Extracts a 16x16/small PNG data URI once per unique executable path.
    // Returns empty string if unavailable.
    const std::string& get_or_extract(const std::string& exe_path_utf8);

    // Returns true if this path has not been pushed to the UI yet, marking it sent.
    bool mark_unsent(const std::string& exe_path_utf8);

    void reset_sent() { sent_keys_.clear(); }

private:
    static constexpr size_t kMaxCachedIcons = 256;
    void* factory_ = nullptr; // IWICImagingFactory*
    bool com_initialized_ = false;
    std::unordered_map<std::string, std::string> cache_;
    std::unordered_set<std::string> sent_keys_;
    std::string empty_;

    void ensure_factory();
    std::string extract_png_data_uri(const std::wstring& exe_path);
};

} // namespace procray
