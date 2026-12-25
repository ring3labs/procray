#pragma once

#include "core/json.hpp"
#include "core/win_utils.hpp"

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace procray {

struct GpuInfo {
    std::string name;
    std::string vendor; // "NVIDIA" | "AMD" | "Intel" | "Other"
    uint32_t vendor_id = 0;
    uint64_t luid_key = 0;
    double utilization_percent = 0.0;
    uint64_t vram_used_bytes = 0;
    uint64_t vram_total_bytes = 0;
    uint64_t shared_total_bytes = 0;
    bool has_temp = false;
    int temp_c = 0;
    bool has_power = false;
    double power_watts = 0.0;
    bool has_fan = false;
    int fan_percent = 0;
    bool has_clock = false;
    uint32_t clock_mhz = 0;
};

struct DiskVolumeInfo {
    std::string letter; // e.g. "C:"
    std::string label;
    std::string fs;
    uint64_t total_bytes = 0;
    uint64_t free_bytes = 0;
    uint64_t used_bytes = 0;
};

struct DiskInfo {
    int index = -1;
    std::string model;
    std::string media_type; // "NVMe" | "SSD" | "HDD" | "Disk"
    std::string bus_type;   // "NVMe" | "SATA" | "USB" | "SAS" | "RAID" | "Other"
    std::string letters;    // e.g. "C:" or "D:, F:"
    std::vector<DiskVolumeInfo> volumes;
    double active_percent = 0.0;
    uint64_t read_bytes_per_sec = 0;
    uint64_t write_bytes_per_sec = 0;
    uint64_t total_bytes = 0;
    uint64_t used_bytes = 0;
    uint64_t free_bytes = 0;
    double used_percent = 0.0;
    bool has_temp = false;
    int temp_c = 0;
};

struct NetAdapterInfo {
    uint64_t luid = 0;
    std::string name;
    std::string description;
    std::string media; // "Ethernet" | "Wi-Fi" | "Other"
    uint64_t link_speed_bps = 0;
    uint64_t rx_bytes_per_sec = 0;
    uint64_t tx_bytes_per_sec = 0;
    uint64_t total_rx_bytes = 0;
    uint64_t total_tx_bytes = 0;
};

struct PowerInfo {
    bool has_battery = false;
    int percent = 0;
    bool charging = false;
    bool ac_online = true;
    int life_seconds = -1;
};

struct HardwareSnapshot {
    std::string cpu_name;
    uint32_t cpu_clock_mhz = 0;
    uint32_t cpu_max_clock_mhz = 0;
    bool has_cpu_temp = false;
    int cpu_temp_c = 0;
    std::string cpu_temp_source; // "HWiNFO" | "CoreTemp" | "LHM" | "OHM" | "ACPI" | ""
    uint64_t uptime_seconds = 0;
    uint64_t commit_used_bytes = 0;
    uint64_t commit_limit_bytes = 0;

    std::vector<GpuInfo> gpus;
    std::vector<DiskInfo> disks;
    std::vector<NetAdapterInfo> net_adapters;
    PowerInfo power{};

    // Aggregates for dashboard KPI cards
    double max_disk_active_percent = 0.0;
    uint64_t total_disk_read_bps = 0;
    uint64_t total_disk_write_bps = 0;
    uint64_t total_net_rx_bps = 0;
    uint64_t total_net_tx_bps = 0;
    int ssd_count = 0;
    int hdd_count = 0;
};

struct HardwareSampleOptions {
    bool sample_gpu = true;
    bool sample_disks = true;
    bool sample_network = true;
    bool sample_sensors = true;
};

class HardwareMonitor {
public:
    HardwareMonitor();
    ~HardwareMonitor();

    HardwareMonitor(const HardwareMonitor&) = delete;
    HardwareMonitor& operator=(const HardwareMonitor&) = delete;

    HardwareSnapshot capture(const HardwareSampleOptions& opts = {});

    static JsonValue to_json(const HardwareSnapshot& hw);

private:
    struct PrevNetSample {
        uint64_t rx_bytes = 0;
        uint64_t tx_bytes = 0;
        uint64_t qpc = 0;
    };

    struct StaticDiskMeta {
        int index = -1;
        std::string model;
        std::string media_type;
        std::string bus_type;
    };

    void init_cpu_static();
    void init_pdh();
    void init_nvml();
    void shutdown_nvml();
    void refresh_disk_metadata_if_needed();

    void sample_cpu_and_memory(HardwareSnapshot& out, bool read_sensors);
    bool read_cpu_temp_hybrid(int& temp_c_out, std::string& source_out);
    bool read_cpu_temp_hwinfo(int& temp_c_out);
    bool read_cpu_temp_coretemp(int& temp_c_out);
    bool read_cpu_temp_wmi(const wchar_t* wmi_namespace, int& temp_c_out);
    bool read_cpu_temp_acpi_pdh(int& temp_c_out);
    void sample_gpus(HardwareSnapshot& out, bool read_sensors);
    void sample_disks(HardwareSnapshot& out, bool read_sensors);
    void sample_network(HardwareSnapshot& out);
    void sample_power(HardwareSnapshot& out);

    std::string cpu_name_;
    uint32_t logical_cores_ = 1;
    uint64_t qpc_freq_ = 1;

    // PDH query handles (opaque void* to keep header free of pdh.h)
    void* pdh_query_ = nullptr;
    void* pdh_gpu_eng_ = nullptr;
    void* pdh_gpu_mem_ = nullptr;
    void* pdh_disk_time_ = nullptr;
    void* pdh_disk_read_ = nullptr;
    void* pdh_disk_write_ = nullptr;
    void* pdh_thermal_hp_ = nullptr;
    void* pdh_thermal_k_ = nullptr;
    bool pdh_primed_ = false;

    // Backoff timers for optional sensor probes (avoid wasted overhead when tools aren't running)
    uint64_t next_hwinfo_probe_tick_ = 0;
    uint64_t next_coretemp_probe_tick_ = 0;
    uint64_t next_lhm_probe_tick_ = 0;
    uint64_t next_ohm_probe_tick_ = 0;
    uint64_t last_cpu_temp_tick_ = 0;
    bool cached_has_cpu_temp_ = false;
    int cached_cpu_temp_c_ = 0;
    std::string cached_cpu_temp_src_;

    // Optional runtime NVIDIA NVML handle
    HMODULE nvml_mod_ = nullptr;
    bool nvml_ready_ = false;
    void* nvml_procs_ = nullptr;

    // Cached static disk metadata (refreshed periodically)
    uint64_t last_disk_meta_tick_ = 0;
    std::unordered_map<int, StaticDiskMeta> disk_meta_cache_;

    // Network rate baselines
    std::unordered_map<uint64_t, PrevNetSample> prev_net_;
};

} // namespace procray
