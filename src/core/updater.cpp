#include "core/updater.hpp"
#include "core/settings.hpp"

#include <bcrypt.h>
#include <shlobj.h>
#include <winhttp.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdio>
#include <vector>

namespace procray {

namespace {

constexpr wchar_t kLatestReleaseUrl[] =
    L"https://api.github.com/repos/ring3labs/procray/releases/latest";
constexpr uint64_t kMaxReleaseJsonBytes = 512 * 1024;
constexpr uint64_t kMaxChecksumBytes = 64 * 1024;
constexpr uint64_t kMinBinaryBytes = 64 * 1024;
constexpr uint64_t kMaxBinaryBytes = 50 * 1024 * 1024;

class WinHttpHandle {
public:
    WinHttpHandle() noexcept = default;
    explicit WinHttpHandle(HINTERNET h) noexcept : h_(h) {}
    ~WinHttpHandle() { reset(); }

    WinHttpHandle(const WinHttpHandle&) = delete;
    WinHttpHandle& operator=(const WinHttpHandle&) = delete;

    HINTERNET get() const noexcept { return h_; }
    explicit operator bool() const noexcept { return h_ != nullptr; }

    void reset(HINTERNET nh = nullptr) noexcept {
        if (h_) WinHttpCloseHandle(h_);
        h_ = nh;
    }

private:
    HINTERNET h_ = nullptr;
};

bool IsAllowedGitHubHost(std::wstring_view host) {
    std::wstring lower = ToLowerWide(host);
    if (lower == L"api.github.com" || lower == L"github.com") return true;
    static constexpr std::wstring_view kGhSuffix = L".github.com";
    static constexpr std::wstring_view kGucSuffix = L".githubusercontent.com";
    if (lower.size() > kGhSuffix.size() &&
        lower.compare(lower.size() - kGhSuffix.size(), kGhSuffix.size(), kGhSuffix) == 0) {
        return true;
    }
    if (lower.size() > kGucSuffix.size() &&
        lower.compare(lower.size() - kGucSuffix.size(), kGucSuffix.size(), kGucSuffix) == 0) {
        return true;
    }
    return false;
}

bool ValidateHttpsGitHubUrl(const std::wstring& url,
                            std::wstring& host_out,
                            INTERNET_PORT& port_out,
                            std::wstring& path_out,
                            std::string& code_out,
                            std::string& error_out) {
    wchar_t host_buf[256]{};
    wchar_t path_buf[2048]{};
    URL_COMPONENTSW uc{};
    uc.dwStructSize = sizeof(uc);
    uc.lpszHostName = host_buf;
    uc.dwHostNameLength = _countof(host_buf);
    uc.lpszUrlPath = path_buf;
    uc.dwUrlPathLength = _countof(path_buf);

    if (!WinHttpCrackUrl(url.c_str(), 0, 0, &uc)) {
        code_out = "invalid_url";
        error_out = "Invalid update URL format.";
        return false;
    }
    if (uc.nScheme != INTERNET_SCHEME_HTTPS) {
        code_out = "non_https";
        error_out = "Refused non-HTTPS update URL.";
        return false;
    }
    host_out.assign(host_buf, uc.dwHostNameLength);
    path_out.assign(path_buf, uc.dwUrlPathLength);
    if (path_out.empty()) path_out = L"/";
    port_out = uc.nPort ? uc.nPort : INTERNET_DEFAULT_HTTPS_PORT;

    if (!IsAllowedGitHubHost(host_out)) {
        code_out = "untrusted_host";
        error_out = "Refused untrusted update host: " + WideToUtf8(host_out);
        return false;
    }
    return true;
}

struct HttpRequestCtx {
    WinHttpHandle session;
    WinHttpHandle connect;
    WinHttpHandle request;
    DWORD status_code = 0;
    uint64_t content_length = 0;
};

bool OpenGitHubHttpsRequest(const std::wstring& url,
                            const wchar_t* accept_header,
                            HttpRequestCtx& ctx,
                            std::string& code_out,
                            std::string& error_out) {
    std::wstring host, path;
    INTERNET_PORT port = INTERNET_DEFAULT_HTTPS_PORT;
    if (!ValidateHttpsGitHubUrl(url, host, port, path, code_out, error_out)) {
        return false;
    }

    ctx.session.reset(WinHttpOpen(L"ProcRay-Updater/1.3 (Windows x64)",
                                  WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                  WINHTTP_NO_PROXY_NAME,
                                  WINHTTP_NO_PROXY_BYPASS, 0));
    if (!ctx.session) {
        ctx.session.reset(WinHttpOpen(L"ProcRay-Updater/1.3 (Windows x64)",
                                      WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                      WINHTTP_NO_PROXY_NAME,
                                      WINHTTP_NO_PROXY_BYPASS, 0));
    }
    if (!ctx.session) {
        code_out = "winhttp_init";
        error_out = "Failed to initialize WinHTTP session.";
        return false;
    }

    WinHttpSetTimeouts(ctx.session.get(), 10000, 10000, 15000, 45000);

    ctx.connect.reset(WinHttpConnect(ctx.session.get(), host.c_str(), port, 0));
    if (!ctx.connect) {
        code_out = "connect_failed";
        error_out = "Failed to connect to GitHub.";
        return false;
    }

    ctx.request.reset(WinHttpOpenRequest(ctx.connect.get(), L"GET", path.c_str(), nullptr,
                                         WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE));
    if (!ctx.request) {
        code_out = "request_failed";
        error_out = "Failed to create HTTPS request.";
        return false;
    }

    DWORD redir = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    WinHttpSetOption(ctx.request.get(), WINHTTP_OPTION_REDIRECT_POLICY, &redir, sizeof(redir));

    if (accept_header && *accept_header) {
        WinHttpAddRequestHeaders(ctx.request.get(), accept_header, static_cast<DWORD>(-1L),
                                 WINHTTP_ADDREQ_FLAG_ADD | WINHTTP_ADDREQ_FLAG_REPLACE);
    }

    if (!WinHttpSendRequest(ctx.request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0,
                            WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
        !WinHttpReceiveResponse(ctx.request.get(), nullptr)) {
        DWORD err = GetLastError();
        if (err == ERROR_WINHTTP_NAME_NOT_RESOLVED || err == ERROR_WINHTTP_CANNOT_CONNECT ||
            err == ERROR_WINHTTP_TIMEOUT) {
            code_out = "offline_timeout";
            error_out = "Unable to reach GitHub (offline or connection timed out).";
        } else {
            code_out = "network_failed";
            error_out = "Network request failed (WinHTTP error " + std::to_string(err) + ").";
        }
        return false;
    }

    // Verify final post-redirect URL stayed on HTTPS GitHub domains
    DWORD final_len = 0;
    WinHttpQueryOption(ctx.request.get(), WINHTTP_OPTION_URL, nullptr, &final_len);
    if (final_len > sizeof(wchar_t)) {
        std::wstring final_url(final_len / sizeof(wchar_t), L'\0');
        if (WinHttpQueryOption(ctx.request.get(), WINHTTP_OPTION_URL, final_url.data(), &final_len)) {
            while (!final_url.empty() && final_url.back() == L'\0') final_url.pop_back();
            std::wstring fhost, fpath;
            INTERNET_PORT fport = 0;
            if (!ValidateHttpsGitHubUrl(final_url, fhost, fport, fpath, code_out, error_out)) {
                return false;
            }
        }
    }

    DWORD status_sz = sizeof(ctx.status_code);
    WinHttpQueryHeaders(ctx.request.get(),
                        WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &ctx.status_code, &status_sz,
                        WINHTTP_NO_HEADER_INDEX);

    wchar_t cl_buf[64]{};
    DWORD cl_sz = sizeof(cl_buf);
    if (WinHttpQueryHeaders(ctx.request.get(), WINHTTP_QUERY_CONTENT_LENGTH,
                            WINHTTP_HEADER_NAME_BY_INDEX, cl_buf, &cl_sz,
                            WINHTTP_NO_HEADER_INDEX)) {
        ctx.content_length = std::wcstoull(cl_buf, nullptr, 10);
    }

    return true;
}

bool HttpGetString(const std::wstring& url,
                   const wchar_t* accept_header,
                   uint64_t max_bytes,
                   std::string& body_out,
                   DWORD& status_out,
                   std::string& code_out,
                   std::string& error_out) {
    HttpRequestCtx ctx;
    if (!OpenGitHubHttpsRequest(url, accept_header, ctx, code_out, error_out)) {
        return false;
    }
    status_out = ctx.status_code;
    body_out.clear();

    std::array<char, 8192> buf{};
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(ctx.request.get(), &avail)) {
            code_out = "response_read_failed";
            error_out = "Failed while reading HTTPS response.";
            return false;
        }
        if (avail == 0) break;

        while (avail > 0) {
            DWORD to_read = static_cast<DWORD>(std::min<DWORD>(avail, static_cast<DWORD>(buf.size())));
            DWORD read = 0;
            if (!WinHttpReadData(ctx.request.get(), buf.data(), to_read, &read)) {
                code_out = "response_read_failed";
                error_out = "Failed while reading HTTPS body.";
                return false;
            }
            if (read == 0) break;
            if (body_out.size() + read > max_bytes) {
                code_out = "response_too_large";
                error_out = "Response payload exceeded safety limit.";
                return false;
            }
            body_out.append(buf.data(), read);
            avail -= read;
        }
    }
    return true;
}

bool HttpDownloadToFile(const std::wstring& url,
                        const std::wstring& dest_path,
                        uint64_t max_bytes,
                        const DownloadProgressCallback& on_progress,
                        std::string& code_out,
                        std::string& error_out) {
    HttpRequestCtx ctx;
    if (!OpenGitHubHttpsRequest(url, L"Accept: application/octet-stream\r\n", ctx, code_out, error_out)) {
        return false;
    }
    if (ctx.status_code != 200) {
        code_out = "http_error";
        error_out = "Download failed with HTTP " + std::to_string(ctx.status_code) + ".";
        return false;
    }
    if (ctx.content_length > max_bytes) {
        code_out = "download_too_large";
        error_out = "Update binary exceeds maximum allowed size.";
        return false;
    }

    UniqueHandle file(CreateFileW(dest_path.c_str(), GENERIC_WRITE, 0, nullptr,
                                  CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!file) {
        code_out = "file_create_failed";
        error_out = "Unable to create temporary update file.";
        return false;
    }

    std::array<char, 32768> buf{};
    uint64_t total_written = 0;
    uint64_t last_reported = 0;

    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(ctx.request.get(), &avail)) {
            file.reset();
            DeleteFileW(dest_path.c_str());
            code_out = "download_interrupted";
            error_out = "Connection interrupted during download.";
            return false;
        }
        if (avail == 0) break;

        while (avail > 0) {
            DWORD to_read = static_cast<DWORD>(std::min<DWORD>(avail, static_cast<DWORD>(buf.size())));
            DWORD read = 0;
            if (!WinHttpReadData(ctx.request.get(), buf.data(), to_read, &read)) {
                file.reset();
                DeleteFileW(dest_path.c_str());
                code_out = "download_interrupted";
                error_out = "Read error during update download.";
                return false;
            }
            if (read == 0) break;
            if (total_written + read > max_bytes) {
                file.reset();
                DeleteFileW(dest_path.c_str());
                code_out = "download_too_large";
                error_out = "Downloaded binary exceeded safety size cap.";
                return false;
            }
            DWORD written = 0;
            if (!WriteFile(file.get(), buf.data(), read, &written, nullptr) || written != read) {
                file.reset();
                DeleteFileW(dest_path.c_str());
                code_out = "disk_write_failed";
                error_out = "Disk write failed while saving update.";
                return false;
            }
            total_written += written;
            avail -= read;

            if (on_progress && (total_written - last_reported >= 32768 || total_written == ctx.content_length)) {
                last_reported = total_written;
                on_progress(total_written, ctx.content_length);
            }
        }
    }

    FlushFileBuffers(file.get());
    file.reset();

    if (total_written < kMinBinaryBytes) {
        DeleteFileW(dest_path.c_str());
        code_out = "download_incomplete";
        error_out = "Downloaded file is unexpectedly small or incomplete.";
        return false;
    }

    if (on_progress) {
        on_progress(total_written, ctx.content_length ? ctx.content_length : total_written);
    }
    return true;
}

bool VerifyPeMagic(const std::wstring& path) {
    UniqueHandle h(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                               OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr));
    if (!h) return false;
    char hdr[64]{};
    DWORD rd = 0;
    if (!ReadFile(h.get(), hdr, sizeof(hdr), &rd, nullptr) || rd < 64) return false;
    return hdr[0] == 'M' && hdr[1] == 'Z';
}

struct SemVer {
    int major = 0;
    int minor = 0;
    int patch = 0;
    bool has_prerelease = false;
};

SemVer ParseSemVer(std::string_view s) {
    SemVer v{};
    while (!s.empty() && (s.front() == ' ' || s.front() == 'v' || s.front() == 'V')) {
        s.remove_prefix(1);
    }
    size_t dash = s.find('-');
    if (dash != std::string_view::npos) {
        v.has_prerelease = true;
        s = s.substr(0, dash);
    }
    int parts[3] = {0, 0, 0};
    int idx = 0;
    size_t i = 0;
    while (i < s.size() && idx < 3) {
        if (s[i] >= '0' && s[i] <= '9') {
            int num = 0;
            while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
                num = num * 10 + (s[i] - '0');
                ++i;
            }
            parts[idx++] = num;
        }
        if (i < s.size() && s[i] == '.') {
            ++i;
        } else {
            break;
        }
    }
    v.major = parts[0];
    v.minor = parts[1];
    v.patch = parts[2];
    return v;
}

std::wstring GetUpdatesDir() {
    std::wstring dir = GetAppDataDir() + L"\\updates";
    SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
    return dir;
}

std::wstring SanitizeVersionForFile(std::string_view ver) {
    std::wstring out;
    for (char c : ver) {
        if ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') || c == '.' || c == '-' || c == '_') {
            out.push_back(static_cast<wchar_t>(c));
        }
    }
    if (out.empty()) out = L"latest";
    return out;
}

bool LaunchProcessDetached(const std::wstring& exe, const std::wstring& args) {
    std::wstring cmd = L"\"" + exe + L"\"";
    if (!args.empty()) {
        cmd += L" ";
        cmd += args;
    }
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), cmd.data(), nullptr, nullptr, FALSE,
                        DETACHED_PROCESS, nullptr, nullptr, &si, &pi)) {
        return false;
    }
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

} // namespace

int CompareSemVer(std::string_view a, std::string_view b) {
    SemVer va = ParseSemVer(a);
    SemVer vb = ParseSemVer(b);
    if (va.major != vb.major) return va.major < vb.major ? -1 : 1;
    if (va.minor != vb.minor) return va.minor < vb.minor ? -1 : 1;
    if (va.patch != vb.patch) return va.patch < vb.patch ? -1 : 1;
    if (va.has_prerelease != vb.has_prerelease) return va.has_prerelease ? -1 : 1;
    return 0;
}

bool ComputeFileSha256(const std::wstring& path, std::string& hex_out, std::string& error_out) {
    hex_out.clear();
    UniqueHandle file(CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                  OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr));
    if (!file) {
        error_out = "Unable to open file for SHA-256 verification.";
        return false;
    }

    BCRYPT_ALG_HANDLE alg = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) != 0) {
        error_out = "Failed to initialize Windows CNG SHA-256 provider.";
        return false;
    }

    DWORD obj_len = 0, cb_res = 0, hash_len = 0;
    bool ok = false;
    if (BCryptGetProperty(alg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&obj_len),
                          sizeof(obj_len), &cb_res, 0) == 0 &&
        BCryptGetProperty(alg, BCRYPT_HASH_LENGTH, reinterpret_cast<PUCHAR>(&hash_len),
                          sizeof(hash_len), &cb_res, 0) == 0 &&
        hash_len == 32) {
        std::vector<UCHAR> hash_obj(obj_len);
        std::array<UCHAR, 32> digest{};
        if (BCryptCreateHash(alg, &hash, hash_obj.data(), obj_len, nullptr, 0, 0) == 0) {
            std::array<UCHAR, 32768> buf{};
            bool read_ok = true;
            for (;;) {
                DWORD rd = 0;
                if (!ReadFile(file.get(), buf.data(), static_cast<DWORD>(buf.size()), &rd, nullptr)) {
                    read_ok = false;
                    break;
                }
                if (rd == 0) break;
                if (BCryptHashData(hash, buf.data(), rd, 0) != 0) {
                    read_ok = false;
                    break;
                }
            }
            if (read_ok && BCryptFinishHash(hash, digest.data(), hash_len, 0) == 0) {
                static constexpr char kHex[] = "0123456789abcdef";
                hex_out.reserve(64);
                for (UCHAR b : digest) {
                    hex_out.push_back(kHex[(b >> 4) & 0xF]);
                    hex_out.push_back(kHex[b & 0xF]);
                }
                ok = true;
            }
            BCryptDestroyHash(hash);
        }
    }
    BCryptCloseAlgorithmProvider(alg, 0);

    if (!ok) {
        error_out = "SHA-256 hash computation failed.";
    }
    return ok;
}

std::string ParseSha256Sums(std::string_view sums_text, std::string_view target_filename) {
    const std::string target_lower = ToLowerAscii(target_filename);
    size_t pos = 0;
    while (pos < sums_text.size()) {
        size_t eol = sums_text.find('\n', pos);
        if (eol == std::string_view::npos) eol = sums_text.size();
        std::string_view line = sums_text.substr(pos, eol - pos);
        pos = (eol < sums_text.size()) ? eol + 1 : sums_text.size();

        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t')) {
            line.remove_suffix(1);
        }
        while (!line.empty() && (line.front() == ' ' || line.front() == '\t')) {
            line.remove_prefix(1);
        }
        if (line.size() < 64) continue;

        std::string_view hex = line.substr(0, 64);
        bool valid_hex = true;
        for (char c : hex) {
            if (!std::isxdigit(static_cast<unsigned char>(c))) {
                valid_hex = false;
                break;
            }
        }
        if (!valid_hex) continue;

        std::string_view rest = line.substr(64);
        while (!rest.empty() && (rest.front() == ' ' || rest.front() == '\t' || rest.front() == '*')) {
            rest.remove_prefix(1);
        }
        std::string lower_name = ToLowerAscii(rest);
        size_t slash = lower_name.find_last_of("/\\");
        std::string_view base_name = (slash != std::string::npos)
                                         ? std::string_view(lower_name).substr(slash + 1)
                                         : std::string_view(lower_name);
        if (lower_name == target_lower || base_name == target_lower) {
            return ToLowerAscii(hex);
        }
    }
    return {};
}

UpdateCheckResult CheckForUpdate(std::string_view current_version) {
    UpdateCheckResult res{};
    res.current_version = std::string(current_version);

    std::string body;
    DWORD status = 0;
    std::string code, err;
    if (!HttpGetString(kLatestReleaseUrl,
                       L"Accept: application/vnd.github+json\r\nX-GitHub-Api-Version: 2022-11-28\r\n",
                       kMaxReleaseJsonBytes, body, status, code, err)) {
        res.error_code = code;
        res.error = err;
        return res;
    }

    if (status == 403 || status == 429) {
        res.error_code = "rate_limit";
        res.error = "GitHub API rate limit reached. Try again later.";
        return res;
    }
    if (status == 404) {
        res.error_code = "no_releases";
        res.error = "No published GitHub releases found yet.";
        return res;
    }
    if (status != 200) {
        res.error_code = "http_error";
        res.error = "GitHub API returned HTTP " + std::to_string(status) + ".";
        return res;
    }

    JsonValue doc;
    if (!ParseJson(body, doc, err) || !doc.is_object()) {
        res.error_code = "parse_json";
        res.error = "Failed to parse GitHub release JSON.";
        return res;
    }

    std::string tag = doc.get_string("tag_name");
    if (tag.empty()) {
        res.error_code = "missing_tag";
        res.error = "Release metadata missing tag_name.";
        return res;
    }
    if (!tag.empty() && (tag[0] == 'v' || tag[0] == 'V')) {
        res.latest_version = tag.substr(1);
    } else {
        res.latest_version = tag;
    }
    res.release_name = doc.get_string("name", tag);
    res.release_notes = doc.get_string("body");
    if (res.release_notes.size() > 2400) {
        res.release_notes.resize(2400);
        res.release_notes += "...";
    }
    res.release_url = doc.get_string("html_url", "https://github.com/ring3labs/procray/releases");
    res.published_at = doc.get_string("published_at");

    if (const auto* assets = doc.find("assets"); assets && assets->is_array()) {
        for (const auto& item : assets->as_array()) {
            std::string name = ToLowerAscii(item.get_string("name"));
            std::string url = item.get_string("browser_download_url");
            if (name == "procray.exe" && !url.empty()) {
                res.download_url = url;
                res.asset_size = static_cast<uint64_t>(std::max<int64_t>(0, item.get_int("size", 0)));
            } else if ((name == "sha256sums.txt" || name == "sha256sums") && !url.empty()) {
                res.checksum_url = url;
            }
        }
    }

    res.update_available = CompareSemVer(current_version, res.latest_version) < 0;
    res.ok = true;
    return res;
}

UpdateDownloadResult DownloadAndVerifyUpdate(const UpdateCheckResult& info,
                                             const DownloadProgressCallback& on_progress) {
    UpdateDownloadResult res{};
    if (info.download_url.empty()) {
        res.error_code = "no_exe_asset";
        res.error = "Release does not contain a procray.exe asset.";
        return res;
    }

    // Fetch expected SHA-256 checksum first if present in the release
    if (!info.checksum_url.empty()) {
        std::string sums_body;
        DWORD status = 0;
        std::string code, err;
        if (!HttpGetString(Utf8ToWide(info.checksum_url), L"Accept: text/plain\r\n",
                           kMaxChecksumBytes, sums_body, status, code, err) ||
            status != 200) {
            res.error_code = "checksum_dl_failed";
            res.error = "Failed to download SHA256SUMS.txt for integrity verification.";
            return res;
        }
        res.expected_sha256 = ParseSha256Sums(sums_body, "procray.exe");
        if (res.expected_sha256.empty()) {
            res.error_code = "checksum_invalid";
            res.error = "SHA256SUMS.txt did not contain a valid hash for procray.exe.";
            return res;
        }
    }

    std::wstring updates_dir = GetUpdatesDir();
    std::wstring ver_clean = SanitizeVersionForFile(info.latest_version);
    std::wstring final_path = updates_dir + L"\\procray-" + ver_clean + L".exe";
    std::wstring part_path = final_path + L".part";

    // Reuse already-staged file if its SHA-256 matches
    if (!res.expected_sha256.empty() && GetFileAttributesW(final_path.c_str()) != INVALID_FILE_ATTRIBUTES) {
        std::string existing_hash, hash_err;
        if (ComputeFileSha256(final_path, existing_hash, hash_err) &&
            existing_hash == res.expected_sha256 && VerifyPeMagic(final_path)) {
            res.ok = true;
            res.sha256_verified = true;
            res.actual_sha256 = existing_hash;
            res.staged_path = final_path;
            return res;
        }
    }

    std::string dl_code, dl_err;
    if (!HttpDownloadToFile(Utf8ToWide(info.download_url), part_path, kMaxBinaryBytes,
                            on_progress, dl_code, dl_err)) {
        res.error_code = dl_code;
        res.error = dl_err;
        return res;
    }

    if (!VerifyPeMagic(part_path)) {
        DeleteFileW(part_path.c_str());
        res.error_code = "invalid_pe";
        res.error = "Downloaded file is not a valid Windows executable.";
        return res;
    }

    std::string hash_err;
    if (!ComputeFileSha256(part_path, res.actual_sha256, hash_err)) {
        res.error_code = "hash_failed";
        DeleteFileW(part_path.c_str());
        res.error = hash_err;
        return res;
    }

    if (!res.expected_sha256.empty()) {
        if (res.actual_sha256 != res.expected_sha256) {
            DeleteFileW(part_path.c_str());
            res.error_code = "hash_mismatch";
            res.error = "SHA-256 checksum mismatch! Update aborted for safety.";
            return res;
        }
        res.sha256_verified = true;
    }

    if (!MoveFileExW(part_path.c_str(), final_path.c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(part_path.c_str());
        res.error_code = "finalize_failed";
        res.error = "Failed to finalize staged update binary.";
        return res;
    }

    res.ok = true;
    res.staged_path = final_path;
    return res;
}

UpdateApplyResult ApplyStagedUpdateAndRelaunch(const std::wstring& staged_path,
                                               bool launch_in_tray) {
    UpdateApplyResult res{};
    if (staged_path.empty() || GetFileAttributesW(staged_path.c_str()) == INVALID_FILE_ATTRIBUTES) {
        res.error_code = "staged_missing";
        res.error = "Staged update binary not found. Please download the update again.";
        return res;
    }

    const std::wstring self_exe = GetSelfExePath();
    if (self_exe.empty()) {
        res.error_code = "self_path_failed";
        res.error = "Unable to resolve current executable path.";
        return res;
    }

    const std::wstring new_local = self_exe + L".new";
    const std::wstring old_local = self_exe + L".old";

    // Attempt direct atomic swap in current executable folder (zero shell scripts)
    if (CopyFileW(staged_path.c_str(), new_local.c_str(), FALSE)) {
        DeleteFileW(old_local.c_str());
        if (MoveFileExW(self_exe.c_str(), old_local.c_str(), MOVEFILE_REPLACE_EXISTING)) {
            if (MoveFileExW(new_local.c_str(), self_exe.c_str(),
                            MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
                DeleteFileW(staged_path.c_str());
                std::wstring args = L"--cleanup-old-exe \"" + old_local + L"\"";
                if (launch_in_tray) {
                    args += L" --tray";
                }
                if (!LaunchProcessDetached(self_exe, args)) {
                    res.error_code = "relaunch_failed";
                    res.error = "Updated binary installed, but failed to relaunch automatically.";
                    return res;
                }
                res.ok = true;
                return res;
            }
            // Rollback if replacing target failed
            MoveFileExW(old_local.c_str(), self_exe.c_str(), MOVEFILE_REPLACE_EXISTING);
        }
        DeleteFileW(new_local.c_str());
    }

    // If install directory is protected (e.g. Program Files), hand off via UAC elevation
    DWORD last_err = GetLastError();
    if (last_err == ERROR_ACCESS_DENIED || last_err == ERROR_SHARING_VIOLATION) {
        std::wstring args = L"--apply-update \"" + self_exe + L"\" " +
                            std::to_wstring(GetCurrentProcessId());
        if (launch_in_tray) {
            args += L" --tray";
        }
        auto sh = reinterpret_cast<intptr_t>(
            ShellExecuteW(nullptr, L"runas", staged_path.c_str(), args.c_str(),
                          nullptr, SW_SHOWNORMAL));
        if (sh > 32) {
            res.ok = true;
            res.elevated_handoff = true;
            return res;
        }
        res.error_code = "uac_required";
        res.error = "Administrator permission is required to update ProcRay in this folder.";
        return res;
    }

    res.error_code = "replace_failed";
    res.error = "Failed to replace procray.exe (Win32 error " + std::to_string(last_err) + ").";
    return res;
}

void CleanupOldExeFile(const std::wstring& old_path) {
    if (old_path.empty()) return;
    const std::wstring lower = ToLowerWide(old_path);
    const std::wstring updates_prefix = ToLowerWide(GetUpdatesDir() + L"\\");
    const bool is_old_exe = lower.size() > 8 &&
                            lower.compare(lower.size() - 8, 8, L".exe.old") == 0;
    const bool is_staged = lower.rfind(updates_prefix, 0) == 0 &&
                           lower.size() > 4 &&
                           lower.compare(lower.size() - 4, 4, L".exe") == 0;
    if (!is_old_exe && !is_staged) return;

    for (int i = 0; i < 35; ++i) {
        if (DeleteFileW(old_path.c_str()) || GetLastError() == ERROR_FILE_NOT_FOUND) {
            return;
        }
        Sleep(100);
    }
}

int RunElevatedApplyUpdate(const std::wstring& target_exe, DWORD parent_pid, bool launch_in_tray) {
    if (target_exe.empty()) return 1;

    if (parent_pid != 0) {
        UniqueHandle proc(OpenProcess(SYNCHRONIZE, FALSE, parent_pid));
        if (proc) {
            WaitForSingleObject(proc.get(), 10000);
        }
    }

    const std::wstring staged_self = GetSelfExePath();
    if (staged_self.empty()) return 1;

    bool copied = false;
    for (int i = 0; i < 40; ++i) {
        if (CopyFileW(staged_self.c_str(), target_exe.c_str(), FALSE)) {
            copied = true;
            break;
        }
        Sleep(150);
    }
    if (!copied) {
        MessageBoxW(nullptr,
                    L"Failed to overwrite procray.exe during update. Make sure ProcRay is closed.",
                    L"ProcRay Updater", MB_OK | MB_ICONERROR);
        return 1;
    }

    std::wstring args = L"--cleanup-old-exe \"" + staged_self + L"\"";
    if (launch_in_tray) {
        args += L" --tray";
    }
    LaunchProcessDetached(target_exe, args);
    return 0;
}

JsonValue UpdateCheckToJson(const UpdateCheckResult& r) {
    JsonValue j = JsonValue::make_object();
    j.set("ok", r.ok);
    j.set("update_available", r.update_available);
    j.set("current_version", r.current_version);
    j.set("latest_version", r.latest_version);
    j.set("release_name", r.release_name);
    j.set("release_notes", r.release_notes);
    j.set("release_url", r.release_url);
    j.set("published_at", r.published_at);
    j.set("download_url", r.download_url);
    j.set("checksum_url", r.checksum_url);
    j.set("asset_size", r.asset_size);
    j.set("error_code", r.error_code);
    j.set("error", r.error);
    return j;
}

} // namespace procray
