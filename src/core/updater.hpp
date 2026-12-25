#pragma once

#include "core/json.hpp"
#include "core/win_utils.hpp"

#include <cstdint>
#include <functional>
#include <string>

namespace procray {

struct UpdateCheckResult {
    bool ok = false;
    bool update_available = false;
    std::string current_version;
    std::string latest_version;
    std::string release_name;
    std::string release_notes;
    std::string release_url;
    std::string published_at;
    std::string download_url;
    std::string checksum_url;
    uint64_t asset_size = 0;
    std::string error_code;
    std::string error;
};

struct UpdateDownloadResult {
    bool ok = false;
    bool sha256_verified = false;
    std::string expected_sha256;
    std::string actual_sha256;
    std::wstring staged_path;
    std::string error_code;
    std::string error;
};

struct UpdateApplyResult {
    bool ok = false;
    bool elevated_handoff = false;
    std::string error_code;
    std::string error;
};

using DownloadProgressCallback = std::function<void(uint64_t downloaded, uint64_t total)>;

// Compare semantic version strings ("1.2.0" vs "v1.10.0").
// Returns < 0 if a < b, 0 if equal, > 0 if a > b.
int CompareSemVer(std::string_view a, std::string_view b);

// Compute lowercase hex SHA-256 of a file using Windows CNG BCrypt.
bool ComputeFileSha256(const std::wstring& path, std::string& hex_out, std::string& error_out);

// Parse a SHA256SUMS.txt payload and extract the expected hash for target_filename (case-insensitive).
std::string ParseSha256Sums(std::string_view sums_text, std::string_view target_filename = "procray.exe");

// Query GitHub Releases latest endpoint for ring3labs/procray.
UpdateCheckResult CheckForUpdate(std::string_view current_version);

// Download release binary into %LOCALAPPDATA%\ProcRay\updates and verify PE header + SHA-256.
UpdateDownloadResult DownloadAndVerifyUpdate(const UpdateCheckResult& info,
                                             const DownloadProgressCallback& on_progress = nullptr);

// Atomically swap running procray.exe with staged verified binary and relaunch.
// Falls back to elevated --apply-update handoff if the install folder requires admin rights.
UpdateApplyResult ApplyStagedUpdateAndRelaunch(const std::wstring& staged_path,
                                               bool launch_in_tray);

// Helper routines invoked via CLI flags during relaunch handoff.
void CleanupOldExeFile(const std::wstring& old_path);
int RunElevatedApplyUpdate(const std::wstring& target_exe, DWORD parent_pid, bool launch_in_tray);

JsonValue UpdateCheckToJson(const UpdateCheckResult& r);

} // namespace procray
