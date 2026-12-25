#include "core/hardware_monitor.hpp"

#include <dxgi1_4.h>
#include <iphlpapi.h>
#include <netioapi.h>
#include <pdh.h>
#include <pdhmsg.h>
#include <powerbase.h>
#include <psapi.h>
#include <wbemidl.h>
#include <winioctl.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwctype>
#include <map>
#include <set>
#include <tuple>

namespace procray {

namespace {

// Must match NT PROCESSOR_POWER_INFORMATION layout for CallNtPowerInformation(ProcessorInformation)
struct ProcessorPowerInfo {
    ULONG Number;
    ULONG MaxMhz;
    ULONG CurrentMhz;
    ULONG MhzLimit;
    ULONG MaxIdleState;
    ULONG CurrentIdleState;
};

// Optional runtime NVIDIA NVML ABI definitions (loaded dynamically, zero static dependency)
struct NvmlUtilization {
    unsigned int gpu;
    unsigned int memory;
};

struct NvmlMemory {
    unsigned long long total;
    unsigned long long free;
    unsigned long long used;
};

struct NvmlProcs {
    using InitFn = int (*)();
    using ShutdownFn = int (*)();
    using GetCountFn = int (*)(unsigned int*);
    using GetHandleFn = int (*)(unsigned int, void**);
    using GetNameFn = int (*)(void*, char*, unsigned int);
    using GetUtilFn = int (*)(void*, NvmlUtilization*);
    using GetMemFn = int (*)(void*, NvmlMemory*);
    using GetTempFn = int (*)(void*, unsigned int, unsigned int*);
    using GetPowerFn = int (*)(void*, unsigned int*);
    using GetFanFn = int (*)(void*, unsigned int*);
    using GetClockFn = int (*)(void*, unsigned int, unsigned int*);

    InitFn init = nullptr;
    ShutdownFn shutdown = nullptr;
    GetCountFn get_count = nullptr;
    GetHandleFn get_handle = nullptr;
    GetNameFn get_name = nullptr;
    GetUtilFn get_util = nullptr;
    GetMemFn get_mem = nullptr;
    GetTempFn get_temp = nullptr;
    GetPowerFn get_power = nullptr;
    GetFanFn get_fan = nullptr;
    GetClockFn get_clock = nullptr;
};

std::string TrimSpaces(std::string_view sv) {
    size_t a = 0;
    while (a < sv.size() && std::isspace(static_cast<unsigned char>(sv[a]))) ++a;
    size_t b = sv.size();
    while (b > a && std::isspace(static_cast<unsigned char>(sv[b - 1]))) --b;
    std::string out;
    out.reserve(b - a);
    bool prev_sp = false;
    for (size_t i = a; i < b; ++i) {
        char c = sv[i];
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!prev_sp) out.push_back(' ');
            prev_sp = true;
        } else {
            out.push_back(c);
            prev_sp = false;
        }
    }
    return out;
}

uint64_t PackLuid(const LUID& luid) noexcept {
    return (static_cast<uint64_t>(static_cast<uint32_t>(luid.HighPart)) << 32) |
           static_cast<uint64_t>(luid.LowPart);
}

std::string VendorFromId(UINT vid) {
    switch (vid) {
        case 0x10DE: return "NVIDIA";
        case 0x1002:
        case 0x1022: return "AMD";
        case 0x8086: return "Intel";
        case 0x1414: return "Microsoft";
        default:     return "GPU";
    }
}

bool IsLikelyVirtualGpu(const DXGI_ADAPTER_DESC1& desc, const std::string& name) {
    if ((desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) != 0) return true;
    const std::string lower = ToLowerAscii(name);
    if (lower.find("microsoft basic render") != std::string::npos ||
        lower.find("virtual display") != std::string::npos ||
        lower.find("parsec virtual") != std::string::npos ||
        lower.find("idd sample") != std::string::npos) {
        return true;
    }
    if (desc.VendorId == 0x1414 && desc.DedicatedVideoMemory == 0) return true;
    return false;
}

bool ParsePdhGpuLuid(std::wstring_view inst, uint64_t& luid_out, std::wstring& eng_type_out) {
    const size_t pos = inst.find(L"luid_0x");
    if (pos == std::wstring_view::npos) return false;
    size_t p = pos + 7;
    wchar_t* end1 = nullptr;
    std::wstring tmp(inst.substr(p));
    unsigned long hi = std::wcstoul(tmp.c_str(), &end1, 16);
    if (!end1 || end1[0] != L'_' || end1[1] != L'0' || (end1[2] != L'x' && end1[2] != L'X')) {
        return false;
    }
    wchar_t* end2 = nullptr;
    unsigned long lo = std::wcstoul(end1 + 3, &end2, 16);
    luid_out = (static_cast<uint64_t>(hi) << 32) | static_cast<uint64_t>(lo);

    const size_t et = inst.find(L"engtype_");
    if (et != std::wstring_view::npos) {
        eng_type_out.assign(inst.substr(et + 8));
    } else {
        eng_type_out = L"3D";
    }
    return true;
}

bool ParsePhysicalDiskInstance(std::wstring_view inst, int& idx_out, std::vector<wchar_t>& letters_out) {
    letters_out.clear();
    if (inst.empty() || inst == L"_Total") return false;
    if (!std::iswdigit(inst[0])) return false;
    int val = 0;
    size_t i = 0;
    while (i < inst.size() && std::iswdigit(inst[i])) {
        val = val * 10 + static_cast<int>(inst[i] - L'0');
        ++i;
    }
    if (i < inst.size() && inst[i] != L' ') return false;
    idx_out = val;
    for (; i + 1 < inst.size(); ++i) {
        if (std::iswalpha(inst[i]) && inst[i + 1] == L':') {
            letters_out.push_back(static_cast<wchar_t>(std::towupper(inst[i])));
        }
    }
    return true;
}

std::string BusTypeToString(STORAGE_BUS_TYPE bus) {
    switch (bus) {
        case BusTypeNvme:  return "NVMe";
        case BusTypeSata:  return "SATA";
        case BusTypeUsb:   return "USB";
        case BusTypeSas:   return "SAS";
        case BusTypeRAID:  return "RAID";
        case BusTypeScsi:  return "SCSI";
        case BusTypeAta:
        case BusTypeAtapi: return "ATA";
        case BusTypeSd:
        case BusTypeMmc:   return "SD";
        case BusTypeVirtual:
        case BusTypeFileBackedVirtual: return "Virtual";
        default:           return "Storage";
    }
}

void QueryPhysicalDiskStaticProps(int disk_idx, std::string& model_out,
                                  std::string& media_out, std::string& bus_out) {
    model_out = "PhysicalDrive" + std::to_string(disk_idx);
    media_out = "Disk";
    bus_out = "Storage";

    std::wstring dev_path = L"\\\\.\\PhysicalDrive" + std::to_wstring(disk_idx);
    // Access=0 allows querying storage metadata without Administrator elevation
    UniqueHandle h(CreateFileW(dev_path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, 0, nullptr));
    if (!h) return;

    STORAGE_BUS_TYPE bus_type = BusTypeUnknown;

    // 1. Model & Bus type
    {
        STORAGE_PROPERTY_QUERY q{};
        q.PropertyId = StorageDeviceProperty;
        q.QueryType = PropertyStandardQuery;
        std::array<BYTE, 1024> buf{};
        DWORD bytes_ret = 0;
        if (DeviceIoControl(h.get(), IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q),
                            buf.data(), static_cast<DWORD>(buf.size()), &bytes_ret, nullptr) &&
            bytes_ret >= sizeof(STORAGE_DEVICE_DESCRIPTOR)) {
            const auto* desc = reinterpret_cast<const STORAGE_DEVICE_DESCRIPTOR*>(buf.data());
            bus_type = desc->BusType;
            bus_out = BusTypeToString(bus_type);

            std::string vendor, product;
            if (desc->VendorIdOffset > 0 && desc->VendorIdOffset < bytes_ret) {
                vendor = TrimSpaces(reinterpret_cast<const char*>(buf.data() + desc->VendorIdOffset));
            }
            if (desc->ProductIdOffset > 0 && desc->ProductIdOffset < bytes_ret) {
                product = TrimSpaces(reinterpret_cast<const char*>(buf.data() + desc->ProductIdOffset));
            }
            if (!product.empty()) {
                if (!vendor.empty() && ToLowerAscii(product).find(ToLowerAscii(vendor)) == std::string::npos) {
                    model_out = vendor + " " + product;
                } else {
                    model_out = product;
                }
            }
        }
    }

    // 2. NVMe / SSD vs HDD via Seek Penalty
    if (bus_type == BusTypeNvme) {
        media_out = "NVMe";
        return;
    }

    {
        STORAGE_PROPERTY_QUERY q{};
        q.PropertyId = StorageDeviceSeekPenaltyProperty;
        q.QueryType = PropertyStandardQuery;
        DEVICE_SEEK_PENALTY_DESCRIPTOR spd{};
        DWORD bytes_ret = 0;
        if (DeviceIoControl(h.get(), IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q),
                            &spd, sizeof(spd), &bytes_ret, nullptr) &&
            bytes_ret >= sizeof(spd)) {
            media_out = spd.IncursSeekPenalty ? "HDD" : "SSD";
            return;
        }
    }

    // Fallback heuristic on model string if SeekPenalty query was unsupported
    const std::string lower = ToLowerAscii(model_out);
    if (lower.find("nvme") != std::string::npos) {
        media_out = "NVMe";
    } else if (lower.find("ssd") != std::string::npos || lower.find("solid state") != std::string::npos) {
        media_out = "SSD";
    } else {
        media_out = "HDD";
    }
}

bool QueryPhysicalDiskTemperature(int disk_idx, int& temp_c_out) {
    std::wstring dev_path = L"\\\\.\\PhysicalDrive" + std::to_wstring(disk_idx);
    UniqueHandle h(CreateFileW(dev_path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, 0, nullptr));
    if (!h) return false;

    STORAGE_PROPERTY_QUERY q{};
    q.PropertyId = StorageDeviceTemperatureProperty;
    q.QueryType = PropertyStandardQuery;
    std::array<BYTE, 512> buf{};
    DWORD bytes_ret = 0;
    if (!DeviceIoControl(h.get(), IOCTL_STORAGE_QUERY_PROPERTY, &q, sizeof(q),
                         buf.data(), static_cast<DWORD>(buf.size()), &bytes_ret, nullptr)) {
        return false;
    }
    if (bytes_ret < sizeof(STORAGE_TEMPERATURE_DATA_DESCRIPTOR)) return false;
    const auto* desc = reinterpret_cast<const STORAGE_TEMPERATURE_DATA_DESCRIPTOR*>(buf.data());
    if (desc->InfoCount == 0) return false;
    int t = static_cast<int>(desc->TemperatureInfo[0].Temperature);
    if (t <= 0 || t > 115) return false;
    temp_c_out = t;
    return true;
}

int ResolveVolumeDiskIndex(wchar_t drive_letter) {
    std::wstring path = L"\\\\.\\";
    path.push_back(drive_letter);
    path.push_back(L':');
    UniqueHandle h(CreateFileW(path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                               nullptr, OPEN_EXISTING, 0, nullptr));
    if (!h) return -1;

    std::array<BYTE, 256> buf{};
    DWORD bytes_ret = 0;
    if (!DeviceIoControl(h.get(), IOCTL_VOLUME_GET_VOLUME_DISK_EXTENTS, nullptr, 0,
                         buf.data(), static_cast<DWORD>(buf.size()), &bytes_ret, nullptr)) {
        return -1;
    }
    if (bytes_ret < sizeof(VOLUME_DISK_EXTENTS)) return -1;
    const auto* ext = reinterpret_cast<const VOLUME_DISK_EXTENTS*>(buf.data());
    if (ext->NumberOfDiskExtents == 0) return -1;
    return static_cast<int>(ext->Extents[0].DiskNumber);
}

template <typename Fn>
void ForEachPdhArrayItem(void* counter_handle, Fn&& fn) {
    if (!counter_handle) return;
    DWORD buf_size = 0;
    DWORD item_count = 0;
    PDH_STATUS st = PdhGetFormattedCounterArrayW(
        static_cast<PDH_HCOUNTER>(counter_handle), PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
        &buf_size, &item_count, nullptr);
    if (st != static_cast<PDH_STATUS>(PDH_MORE_DATA) || buf_size == 0) return;

    std::vector<BYTE> buf(buf_size);
    auto* items = reinterpret_cast<PPDH_FMT_COUNTERVALUE_ITEM_W>(buf.data());
    st = PdhGetFormattedCounterArrayW(
        static_cast<PDH_HCOUNTER>(counter_handle), PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
        &buf_size, &item_count, items);
    if (st != ERROR_SUCCESS) return;

    for (DWORD i = 0; i < item_count; ++i) {
        const auto& it = items[i];
        if (!it.szName) continue;
        if (it.FmtValue.CStatus != PDH_CSTATUS_VALID_DATA &&
            it.FmtValue.CStatus != PDH_CSTATUS_NEW_DATA) {
            continue;
        }
        double v = it.FmtValue.doubleValue;
        if (!std::isfinite(v)) continue;
        fn(std::wstring_view(it.szName), v);
    }
}

bool IsIgnoredNetAdapter(const MIB_IF_ROW2& row) {
    if (row.OperStatus != IfOperStatusUp) return true;
    if (row.InterfaceAndOperStatusFlags.FilterInterface) return true;
    if (!row.InterfaceAndOperStatusFlags.HardwareInterface) return true;
    if (row.Type != IF_TYPE_ETHERNET_CSMACD && row.Type != IF_TYPE_IEEE80211) return true;
    std::string desc = ToLowerAscii(WideToUtf8(row.Description));
    if (desc.find("loopback") != std::string::npos ||
        desc.find("virtual") != std::string::npos ||
        desc.find("hyper-v") != std::string::npos ||
        desc.find("vmware") != std::string::npos ||
        desc.find("vbox") != std::string::npos ||
        desc.find("wintun") != std::string::npos ||
        desc.find("tap-") != std::string::npos ||
        desc.find("miniport") != std::string::npos) {
        return true;
    }
    return false;
}

} // namespace

HardwareMonitor::HardwareMonitor() {
    SYSTEM_INFO si{};
    GetSystemInfo(&si);
    logical_cores_ = std::max<uint32_t>(1u, static_cast<uint32_t>(si.dwNumberOfProcessors));

    LARGE_INTEGER freq{};
    QueryPerformanceFrequency(&freq);
    qpc_freq_ = freq.QuadPart > 0 ? static_cast<uint64_t>(freq.QuadPart) : 10000000ULL;

    init_cpu_static();
    init_pdh();
    init_nvml();
}

HardwareMonitor::~HardwareMonitor() {
    shutdown_nvml();
    if (pdh_query_) {
        PdhCloseQuery(static_cast<PDH_HQUERY>(pdh_query_));
        pdh_query_ = nullptr;
    }
}

void HardwareMonitor::init_cpu_static() {
    HKEY hkey = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE,
                      L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",
                      0, KEY_QUERY_VALUE, &hkey) == ERROR_SUCCESS) {
        wchar_t buf[256]{};
        DWORD type = 0;
        DWORD size = sizeof(buf);
        if (RegQueryValueExW(hkey, L"ProcessorNameString", nullptr, &type,
                             reinterpret_cast<LPBYTE>(buf), &size) == ERROR_SUCCESS &&
            type == REG_SZ) {
            cpu_name_ = TrimSpaces(WideToUtf8(buf));
        }
        RegCloseKey(hkey);
    }
    if (cpu_name_.empty()) {
        cpu_name_ = "Windows x64 CPU";
    }
}

void HardwareMonitor::init_pdh() {
    PDH_HQUERY query = nullptr;
    if (PdhOpenQueryW(nullptr, 0, &query) != ERROR_SUCCESS || !query) return;
    pdh_query_ = query;

    auto add_counter = [&](const wchar_t* path, void*& out_handle) {
        PDH_HCOUNTER h = nullptr;
        if (PdhAddEnglishCounterW(query, path, 0, &h) == ERROR_SUCCESS && h) {
            out_handle = h;
        }
    };

    add_counter(L"\\GPU Engine(*)\\Utilization Percentage", pdh_gpu_eng_);
    add_counter(L"\\GPU Adapter Memory(*)\\Dedicated Usage", pdh_gpu_mem_);
    add_counter(L"\\PhysicalDisk(*)\\% Disk Time", pdh_disk_time_);
    add_counter(L"\\PhysicalDisk(*)\\Disk Read Bytes/sec", pdh_disk_read_);
    add_counter(L"\\PhysicalDisk(*)\\Disk Write Bytes/sec", pdh_disk_write_);
    add_counter(L"\\Thermal Zone Information(*)\\High Precision Temperature", pdh_thermal_hp_);
    add_counter(L"\\Thermal Zone Information(*)\\Temperature", pdh_thermal_k_);

    if (PdhCollectQueryData(query) == ERROR_SUCCESS) {
        pdh_primed_ = true;
    }
}

void HardwareMonitor::init_nvml() {
    nvml_mod_ = LoadLibraryW(L"nvml.dll");
    if (!nvml_mod_) {
        wchar_t pf[MAX_PATH]{};
        if (GetEnvironmentVariableW(L"ProgramFiles", pf, _countof(pf)) > 0) {
            std::wstring alt = std::wstring(pf) + L"\\NVIDIA Corporation\\NVSMI\\nvml.dll";
            nvml_mod_ = LoadLibraryW(alt.c_str());
        }
    }
    if (!nvml_mod_) return;

    auto* p = new NvmlProcs{};
    p->init = reinterpret_cast<NvmlProcs::InitFn>(GetProcAddress(nvml_mod_, "nvmlInit_v2"));
    if (!p->init) {
        p->init = reinterpret_cast<NvmlProcs::InitFn>(GetProcAddress(nvml_mod_, "nvmlInit"));
    }
    p->shutdown = reinterpret_cast<NvmlProcs::ShutdownFn>(GetProcAddress(nvml_mod_, "nvmlShutdown"));
    p->get_count = reinterpret_cast<NvmlProcs::GetCountFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetCount_v2"));
    p->get_handle = reinterpret_cast<NvmlProcs::GetHandleFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetHandleByIndex_v2"));
    p->get_name = reinterpret_cast<NvmlProcs::GetNameFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetName"));
    p->get_util = reinterpret_cast<NvmlProcs::GetUtilFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetUtilizationRates"));
    p->get_mem = reinterpret_cast<NvmlProcs::GetMemFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetMemoryInfo"));
    p->get_temp = reinterpret_cast<NvmlProcs::GetTempFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetTemperature"));
    p->get_power = reinterpret_cast<NvmlProcs::GetPowerFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetPowerUsage"));
    p->get_fan = reinterpret_cast<NvmlProcs::GetFanFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetFanSpeed"));
    p->get_clock = reinterpret_cast<NvmlProcs::GetClockFn>(GetProcAddress(nvml_mod_, "nvmlDeviceGetClockInfo"));

    if (p->init && p->shutdown && p->get_count && p->get_handle && p->init() == 0) {
        nvml_procs_ = p;
        nvml_ready_ = true;
    } else {
        delete p;
        FreeLibrary(nvml_mod_);
        nvml_mod_ = nullptr;
    }
}

void HardwareMonitor::shutdown_nvml() {
    if (nvml_procs_) {
        auto* p = static_cast<NvmlProcs*>(nvml_procs_);
        if (nvml_ready_ && p->shutdown) {
            p->shutdown();
        }
        delete p;
        nvml_procs_ = nullptr;
    }
    nvml_ready_ = false;
    if (nvml_mod_) {
        FreeLibrary(nvml_mod_);
        nvml_mod_ = nullptr;
    }
}

namespace {

#pragma pack(push, 1)
struct HwInfoHeader {
    DWORD dwSignature;
    DWORD dwVersion;
    DWORD dwRevision;
    long long poll_time;
    DWORD dwOffsetOfSensorSection;
    DWORD dwSizeOfSensorElement;
    DWORD dwNumSensorElements;
    DWORD dwOffsetOfReadingSection;
    DWORD dwSizeOfReadingElement;
    DWORD dwNumReadingElements;
};

struct HwInfoReadingElement {
    DWORD tReading; // 1 == SENSOR_TYPE_TEMP
    DWORD dwSensorIndex;
    DWORD dwReadingID;
    char szLabelOrig[128];
    char szLabelUser[128];
    char szUnit[16];
    double Value;
    double ValueMin;
    double ValueMax;
    double ValueAvg;
};

struct CoreTempSharedData {
    unsigned int uiLoad[256];
    unsigned int uiTjMax[128];
    unsigned int uiCoreCnt;
    unsigned int uiCpuCnt;
    float fTemp[256];
    float fVID;
    float fCPUSpeed;
    float fFSBSpeed;
    float fMultiplier;
    char sCPUName[100];
    unsigned char ucFahrenheit;
    unsigned char ucDeltaToTjMax;
};
#pragma pack(pop)

int CpuTempLabelRank(std::string_view label_raw) {
    std::string l = ToLowerAscii(label_raw);
    if (l.find("gpu") != std::string::npos || l.find("nvme") != std::string::npos ||
        l.find("drive") != std::string::npos || l.find("disk") != std::string::npos ||
        l.find("dimm") != std::string::npos || l.find("memory") != std::string::npos ||
        l.find("pch") != std::string::npos || l.find("vrm") != std::string::npos ||
        l.find("motherboard") != std::string::npos || l.find("distance") != std::string::npos ||
        l.find("tjmax") != std::string::npos || l.find("limit") != std::string::npos) {
        return 0;
    }
    if (l.find("cpu package") != std::string::npos || l.find("tctl/tdie") != std::string::npos) return 100;
    if (l.find("cpu die") != std::string::npos || l.find("tdie") != std::string::npos ||
        l.find("tctl") != std::string::npos) return 90;
    if (l.find("core average") != std::string::npos || l.find("core max") != std::string::npos) return 80;
    if (l == "cpu" || l.find("cpu temp") != std::string::npos || l.find("cpu (") != std::string::npos) return 75;
    if (l.find("core #") != std::string::npos || l.find("p-core") != std::string::npos ||
        l.find("cpu core") != std::string::npos) return 60;
    if (l.find("package") != std::string::npos) return 50;
    return 0;
}

} // namespace

bool HardwareMonitor::read_cpu_temp_hwinfo(int& temp_c_out) {
    const uint64_t now = GetTickCount64();
    if (now < next_hwinfo_probe_tick_) return false;

    HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, L"Global\\HWiNFO_SENS_SM2");
    if (!map) {
        next_hwinfo_probe_tick_ = now + 8000ULL;
        return false;
    }

    const void* view = MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0);
    if (!view) {
        CloseHandle(map);
        next_hwinfo_probe_tick_ = now + 8000ULL;
        return false;
    }

    MEMORY_BASIC_INFORMATION mbi{};
    size_t region_sz = 0;
    if (VirtualQuery(view, &mbi, sizeof(mbi)) == sizeof(mbi)) {
        region_sz = mbi.RegionSize;
    }

    bool found = false;
    if (region_sz >= sizeof(HwInfoHeader)) {
        const auto* hdr = static_cast<const HwInfoHeader*>(view);
        if (hdr->dwSignature == 0x53695748u /* 'HWiS' */ &&
            hdr->dwSizeOfReadingElement >= sizeof(HwInfoReadingElement) &&
            hdr->dwNumReadingElements > 0 && hdr->dwNumReadingElements <= 4096) {
            const uint64_t sec_end =
                static_cast<uint64_t>(hdr->dwOffsetOfReadingSection) +
                static_cast<uint64_t>(hdr->dwSizeOfReadingElement) * hdr->dwNumReadingElements;
            if (sec_end <= region_sz) {
                const auto* base = static_cast<const BYTE*>(view) + hdr->dwOffsetOfReadingSection;
                int best_rank = 0;
                double best_temp = 0.0;
                for (DWORD i = 0; i < hdr->dwNumReadingElements; ++i) {
                    const auto* el = reinterpret_cast<const HwInfoReadingElement*>(
                        base + static_cast<size_t>(i) * hdr->dwSizeOfReadingElement);
                    if (el->tReading != 1) continue;
                    if (!std::isfinite(el->Value) || el->Value < 5.0 || el->Value > 125.0) continue;

                    std::string orig(el->szLabelOrig, strnlen(el->szLabelOrig, sizeof(el->szLabelOrig)));
                    std::string user(el->szLabelUser, strnlen(el->szLabelUser, sizeof(el->szLabelUser)));
                    int rank = std::max(CpuTempLabelRank(orig), CpuTempLabelRank(user));
                    if (rank > best_rank || (rank == best_rank && rank > 0 && el->Value > best_temp)) {
                        best_rank = rank;
                        best_temp = el->Value;
                    }
                }
                if (best_rank > 0) {
                    temp_c_out = static_cast<int>(std::lround(best_temp));
                    found = true;
                }
            }
        }
    }

    UnmapViewOfFile(view);
    CloseHandle(map);
    if (!found) {
        next_hwinfo_probe_tick_ = now + 8000ULL;
    }
    return found;
}

bool HardwareMonitor::read_cpu_temp_coretemp(int& temp_c_out) {
    const uint64_t now = GetTickCount64();
    if (now < next_coretemp_probe_tick_) return false;

    HANDLE map = OpenFileMappingW(FILE_MAP_READ, FALSE, L"CoreTempMappingObject");
    if (!map) {
        next_coretemp_probe_tick_ = now + 8000ULL;
        return false;
    }

    const void* view = MapViewOfFile(map, FILE_MAP_READ, 0, 0, sizeof(CoreTempSharedData));
    if (!view) {
        CloseHandle(map);
        next_coretemp_probe_tick_ = now + 8000ULL;
        return false;
    }

    bool found = false;
    const auto* ct = static_cast<const CoreTempSharedData*>(view);
    const unsigned int cores = std::min<unsigned int>(ct->uiCoreCnt, 256u);
    if (cores > 0 && ct->uiCpuCnt > 0 && ct->uiCpuCnt <= 16) {
        float max_c = -100.0f;
        for (unsigned int i = 0; i < cores; ++i) {
            float raw = ct->fTemp[i];
            if (!std::isfinite(raw)) continue;
            float c = raw;
            if (ct->ucDeltaToTjMax != 0 && i < 128 && ct->uiTjMax[i] >= 50 && ct->uiTjMax[i] <= 130) {
                c = static_cast<float>(ct->uiTjMax[i]) - raw;
            } else if (ct->ucFahrenheit != 0) {
                c = (raw - 32.0f) * (5.0f / 9.0f);
            }
            if (c >= 5.0f && c <= 125.0f && c > max_c) {
                max_c = c;
            }
        }
        if (max_c >= 5.0f) {
            temp_c_out = static_cast<int>(std::lround(max_c));
            found = true;
        }
    }

    UnmapViewOfFile(view);
    CloseHandle(map);
    if (!found) {
        next_coretemp_probe_tick_ = now + 8000ULL;
    }
    return found;
}

bool HardwareMonitor::read_cpu_temp_wmi(const wchar_t* wmi_namespace, int& temp_c_out) {
    const bool is_lhm = (std::wcscmp(wmi_namespace, L"ROOT\\LibreHardwareMonitor") == 0);
    uint64_t& next_tick = is_lhm ? next_lhm_probe_tick_ : next_ohm_probe_tick_;
    const uint64_t now = GetTickCount64();
    if (now < next_tick) return false;

    HRESULT com_hr = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    const bool need_uninit = (com_hr == S_OK || com_hr == S_FALSE);

    bool found = false;
    IWbemLocator* loc = nullptr;
    HRESULT hr = CoCreateInstance(CLSID_WbemLocator, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(&loc));
    if (SUCCEEDED(hr) && loc) {
        BSTR ns = SysAllocString(wmi_namespace);
        IWbemServices* svc = nullptr;
        hr = loc->ConnectServer(ns, nullptr, nullptr, nullptr, 0, nullptr, nullptr, &svc);
        SysFreeString(ns);

        if (SUCCEEDED(hr) && svc) {
            CoSetProxyBlanket(svc, RPC_C_AUTHN_WINNT, RPC_C_AUTHZ_NONE, nullptr,
                              RPC_C_AUTHN_LEVEL_CALL, RPC_C_IMP_LEVEL_IMPERSONATE,
                              nullptr, EOAC_NONE);

            BSTR wql = SysAllocString(L"WQL");
            BSTR query = SysAllocString(
                L"SELECT Name, Value FROM Sensor WHERE SensorType='Temperature'");
            IEnumWbemClassObject* enm = nullptr;
            hr = svc->ExecQuery(wql, query,
                                WBEM_FLAG_FORWARD_ONLY | WBEM_FLAG_RETURN_IMMEDIATELY,
                                nullptr, &enm);
            SysFreeString(query);
            SysFreeString(wql);

            if (SUCCEEDED(hr) && enm) {
                int best_rank = 0;
                double best_temp = 0.0;
                IWbemClassObject* obj = nullptr;
                ULONG ret = 0;
                while (enm->Next(250, 1, &obj, &ret) == S_OK && ret > 0 && obj) {
                    VARIANT v_name{}, v_val{};
                    VariantInit(&v_name);
                    VariantInit(&v_val);
                    if (SUCCEEDED(obj->Get(L"Name", 0, &v_name, nullptr, nullptr)) &&
                        SUCCEEDED(obj->Get(L"Value", 0, &v_val, nullptr, nullptr)) &&
                        v_name.vt == VT_BSTR && v_name.bstrVal) {
                        double val = 0.0;
                        bool has_num = false;
                        if (v_val.vt == VT_R4) { val = v_val.fltVal; has_num = true; }
                        else if (v_val.vt == VT_R8) { val = v_val.dblVal; has_num = true; }
                        if (has_num && std::isfinite(val) && val >= 5.0 && val <= 125.0) {
                            int rank = CpuTempLabelRank(WideToUtf8(v_name.bstrVal));
                            if (rank > best_rank || (rank == best_rank && rank > 0 && val > best_temp)) {
                                best_rank = rank;
                                best_temp = val;
                            }
                        }
                    }
                    VariantClear(&v_name);
                    VariantClear(&v_val);
                    obj->Release();
                }
                if (best_rank > 0) {
                    temp_c_out = static_cast<int>(std::lround(best_temp));
                    found = true;
                }
                enm->Release();
            }
            svc->Release();
        }
        loc->Release();
    }

    if (need_uninit) {
        CoUninitialize();
    }

    if (!found) {
        next_tick = now + 20000ULL;
    }
    return found;
}

bool HardwareMonitor::read_cpu_temp_acpi_pdh(int& temp_c_out) {
    if (!pdh_primed_) return false;
    double best_c = -100.0;

    if (pdh_thermal_hp_) {
        ForEachPdhArrayItem(pdh_thermal_hp_, [&](std::wstring_view, double val) {
            if (val > 2000.0 && val < 4200.0) {
                double c = (val / 10.0) - 273.15;
                if (c >= 5.0 && c <= 120.0 && c > best_c) best_c = c;
            }
        });
    }
    if (best_c < 5.0 && pdh_thermal_k_) {
        ForEachPdhArrayItem(pdh_thermal_k_, [&](std::wstring_view, double val) {
            if (val > 200.0 && val < 420.0) {
                double c = val - 273.15;
                if (c >= 5.0 && c <= 120.0 && c > best_c) best_c = c;
            }
        });
    }
    if (best_c >= 5.0) {
        temp_c_out = static_cast<int>(std::lround(best_c));
        return true;
    }
    return false;
}

bool HardwareMonitor::read_cpu_temp_hybrid(int& temp_c_out, std::string& source_out) {
    const uint64_t now = GetTickCount64();
    if (last_cpu_temp_tick_ != 0 && (now - last_cpu_temp_tick_) < 1200ULL) {
        if (cached_has_cpu_temp_) {
            temp_c_out = cached_cpu_temp_c_;
            source_out = cached_cpu_temp_src_;
            return true;
        }
        return false;
    }
    last_cpu_temp_tick_ = now;

    int tc = 0;
    if (read_cpu_temp_hwinfo(tc)) {
        cached_has_cpu_temp_ = true; cached_cpu_temp_c_ = tc; cached_cpu_temp_src_ = "HWiNFO";
    } else if (read_cpu_temp_coretemp(tc)) {
        cached_has_cpu_temp_ = true; cached_cpu_temp_c_ = tc; cached_cpu_temp_src_ = "CoreTemp";
    } else if (read_cpu_temp_wmi(L"ROOT\\LibreHardwareMonitor", tc)) {
        cached_has_cpu_temp_ = true; cached_cpu_temp_c_ = tc; cached_cpu_temp_src_ = "LHM";
    } else if (read_cpu_temp_wmi(L"ROOT\\OpenHardwareMonitor", tc)) {
        cached_has_cpu_temp_ = true; cached_cpu_temp_c_ = tc; cached_cpu_temp_src_ = "OHM";
    } else if (read_cpu_temp_acpi_pdh(tc)) {
        cached_has_cpu_temp_ = true; cached_cpu_temp_c_ = tc; cached_cpu_temp_src_ = "ACPI";
    } else {
        cached_has_cpu_temp_ = false; cached_cpu_temp_c_ = 0; cached_cpu_temp_src_.clear();
    }

    if (cached_has_cpu_temp_) {
        temp_c_out = cached_cpu_temp_c_;
        source_out = cached_cpu_temp_src_;
        return true;
    }
    return false;
}

void HardwareMonitor::sample_cpu_and_memory(HardwareSnapshot& out, bool read_sensors) {
    out.cpu_name = cpu_name_;
    out.uptime_seconds = GetTickCount64() / 1000ULL;

    if (read_sensors) {
        int tc = 0;
        std::string src;
        if (read_cpu_temp_hybrid(tc, src)) {
            out.has_cpu_temp = true;
            out.cpu_temp_c = tc;
            out.cpu_temp_source = std::move(src);
        }
    }

    std::vector<ProcessorPowerInfo> ppi(logical_cores_);
    if (CallNtPowerInformation(ProcessorInformation, nullptr, 0,
                               ppi.data(),
                               static_cast<ULONG>(ppi.size() * sizeof(ProcessorPowerInfo))) == 0) {
        uint64_t sum_cur = 0;
        uint32_t max_mhz = 0;
        for (const auto& info : ppi) {
            sum_cur += info.CurrentMhz;
            if (info.MaxMhz > max_mhz) max_mhz = info.MaxMhz;
        }
        if (!ppi.empty()) {
            out.cpu_clock_mhz = static_cast<uint32_t>(sum_cur / ppi.size());
            out.cpu_max_clock_mhz = max_mhz;
        }
    }

    PERFORMANCE_INFORMATION pi{};
    pi.cb = sizeof(pi);
    if (GetPerformanceInfo(&pi, sizeof(pi))) {
        out.commit_used_bytes = static_cast<uint64_t>(pi.CommitTotal) * pi.PageSize;
        out.commit_limit_bytes = static_cast<uint64_t>(pi.CommitLimit) * pi.PageSize;
    }
}

void HardwareMonitor::sample_gpus(HardwareSnapshot& out, bool read_sensors) {
    // 1. Collect per-LUID PDH GPU utilization (max across engine types, matching Task Manager)
    std::unordered_map<uint64_t, std::map<std::wstring, double>> eng_sums;
    if (pdh_primed_ && pdh_gpu_eng_) {
        ForEachPdhArrayItem(pdh_gpu_eng_, [&](std::wstring_view inst, double val) {
            uint64_t luid = 0;
            std::wstring eng;
            if (ParsePdhGpuLuid(inst, luid, eng)) {
                eng_sums[luid][eng] += std::max(0.0, val);
            }
        });
    }

    std::unordered_map<uint64_t, double> pdh_gpu_util;
    for (const auto& [luid, emap] : eng_sums) {
        double peak = 0.0;
        for (const auto& [_, sum] : emap) {
            if (sum > peak) peak = sum;
        }
        pdh_gpu_util[luid] = std::clamp(peak, 0.0, 100.0);
    }

    std::unordered_map<uint64_t, uint64_t> pdh_gpu_vram;
    if (pdh_primed_ && pdh_gpu_mem_) {
        ForEachPdhArrayItem(pdh_gpu_mem_, [&](std::wstring_view inst, double val) {
            uint64_t luid = 0;
            std::wstring eng;
            if (ParsePdhGpuLuid(inst, luid, eng) && val > 0.0) {
                pdh_gpu_vram[luid] = static_cast<uint64_t>(val);
            }
        });
    }

    // 2. Enumerate real hardware GPUs via DXGI 1.4
    IDXGIFactory1* factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) && factory) {
        std::set<uint64_t> seen_luids;
        struct AdapterKey {
            UINT vendor;
            UINT device;
            UINT subsys;
            uint64_t vram;
            bool operator<(const AdapterKey& o) const {
                return std::tie(vendor, device, subsys, vram) <
                       std::tie(o.vendor, o.device, o.subsys, o.vram);
            }
        };
        std::map<AdapterKey, size_t> seen_hw_keys;

        for (UINT i = 0;; ++i) {
            IDXGIAdapter1* adp = nullptr;
            if (factory->EnumAdapters1(i, &adp) == DXGI_ERROR_NOT_FOUND) break;
            if (!adp) continue;

            DXGI_ADAPTER_DESC1 desc{};
            if (SUCCEEDED(adp->GetDesc1(&desc))) {
                std::string name = TrimSpaces(WideToUtf8(desc.Description));
                uint64_t luid = PackLuid(desc.AdapterLuid);
                if (!IsLikelyVirtualGpu(desc, name) && seen_luids.insert(luid).second) {
                    GpuInfo g{};
                    g.name = name;
                    g.vendor_id = desc.VendorId;
                    g.vendor = VendorFromId(desc.VendorId);
                    g.luid_key = luid;
                    g.vram_total_bytes = static_cast<uint64_t>(desc.DedicatedVideoMemory);
                    g.shared_total_bytes = static_cast<uint64_t>(desc.SharedSystemMemory);

                    const bool has_pdh_util = pdh_gpu_util.find(luid) != pdh_gpu_util.end();
                    if (has_pdh_util) {
                        g.utilization_percent = pdh_gpu_util[luid];
                    }

                    // Live dedicated VRAM usage via IDXGIAdapter3
                    IDXGIAdapter3* adp3 = nullptr;
                    if (SUCCEEDED(adp->QueryInterface(IID_PPV_ARGS(&adp3))) && adp3) {
                        DXGI_QUERY_VIDEO_MEMORY_INFO vmi{};
                        if (SUCCEEDED(adp3->QueryVideoMemoryInfo(
                                0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &vmi))) {
                            g.vram_used_bytes = vmi.CurrentUsage;
                        }
                        adp3->Release();
                    }
                    if (g.vram_used_bytes == 0) {
                        if (auto it = pdh_gpu_vram.find(luid); it != pdh_gpu_vram.end()) {
                            g.vram_used_bytes = it->second;
                        }
                    }

                    // Deduplicate Indirect Display / virtual display mirror adapters that re-expose
                    // the exact same physical GPU with 0 VRAM usage and no PDH activity
                    AdapterKey hw_key{desc.VendorId, desc.DeviceId, desc.SubSysId, g.vram_total_bytes};
                    if (auto kit = seen_hw_keys.find(hw_key); kit != seen_hw_keys.end()) {
                        GpuInfo& existing = out.gpus[kit->second];
                        if (g.vram_used_bytes == 0 && !has_pdh_util) {
                            adp->Release();
                            continue;
                        }
                        if (existing.vram_used_bytes == 0 && g.vram_used_bytes > 0) {
                            existing = std::move(g);
                            adp->Release();
                            continue;
                        }
                    }

                    seen_hw_keys[hw_key] = out.gpus.size();
                    out.gpus.push_back(std::move(g));
                }
            }
            adp->Release();
        }
        factory->Release();
    }

    // 3. Enrich NVIDIA GPUs with optional NVML sensors (Temp °C, Power W, Fan %, Clock MHz, VRAM)
    if (nvml_ready_ && nvml_procs_) {
        auto* nv = static_cast<NvmlProcs*>(nvml_procs_);
        unsigned int count = 0;
        if (nv->get_count(&count) == 0 && count > 0 && count <= 16) {
            std::vector<bool> matched(out.gpus.size(), false);
            for (unsigned int idx = 0; idx < count; ++idx) {
                void* dev = nullptr;
                if (nv->get_handle(idx, &dev) != 0 || !dev) continue;

                char name_buf[128]{};
                std::string nv_name;
                if (nv->get_name && nv->get_name(dev, name_buf, sizeof(name_buf)) == 0) {
                    nv_name = TrimSpaces(name_buf);
                }

                // Find matching DXGI NVIDIA GPU
                int target = -1;
                for (size_t k = 0; k < out.gpus.size(); ++k) {
                    if (matched[k] || out.gpus[k].vendor_id != 0x10DE) continue;
                    if (!nv_name.empty() && ToLowerAscii(out.gpus[k].name) == ToLowerAscii(nv_name)) {
                        target = static_cast<int>(k);
                        break;
                    }
                    if (target < 0) target = static_cast<int>(k);
                }

                GpuInfo* g = nullptr;
                if (target >= 0) {
                    matched[static_cast<size_t>(target)] = true;
                    g = &out.gpus[static_cast<size_t>(target)];
                } else if (!nv_name.empty()) {
                    GpuInfo added{};
                    added.name = nv_name;
                    added.vendor = "NVIDIA";
                    added.vendor_id = 0x10DE;
                    out.gpus.push_back(std::move(added));
                    matched.push_back(true);
                    g = &out.gpus.back();
                }
                if (!g) continue;

                if (nv->get_util) {
                    NvmlUtilization u{};
                    if (nv->get_util(dev, &u) == 0 && u.gpu <= 100) {
                        g->utilization_percent = static_cast<double>(u.gpu);
                    }
                }
                if (nv->get_mem) {
                    NvmlMemory m{};
                    if (nv->get_mem(dev, &m) == 0 && m.total > 0) {
                        g->vram_total_bytes = m.total;
                        g->vram_used_bytes = m.used;
                    }
                }
                if (read_sensors) {
                    if (nv->get_temp) {
                        unsigned int temp = 0;
                        if (nv->get_temp(dev, 0 /* NVML_TEMPERATURE_GPU */, &temp) == 0 &&
                            temp > 0 && temp < 130) {
                            g->has_temp = true;
                            g->temp_c = static_cast<int>(temp);
                        }
                    }
                    if (nv->get_power) {
                        unsigned int mw = 0;
                        if (nv->get_power(dev, &mw) == 0 && mw < 2000000) {
                            g->has_power = true;
                            g->power_watts = static_cast<double>(mw) / 1000.0;
                        }
                    }
                    if (nv->get_fan) {
                        unsigned int fan = 0;
                        if (nv->get_fan(dev, &fan) == 0 && fan <= 100) {
                            g->has_fan = true;
                            g->fan_percent = static_cast<int>(fan);
                        }
                    }
                    if (nv->get_clock) {
                        unsigned int mhz = 0;
                        if (nv->get_clock(dev, 0 /* NVML_CLOCK_GRAPHICS */, &mhz) == 0 && mhz < 10000) {
                            g->has_clock = true;
                            g->clock_mhz = mhz;
                        }
                    }
                }
            }

            // Drop any unmatched ghost NVIDIA DXGI mirror entries that have zero usage
            std::vector<GpuInfo> cleaned;
            cleaned.reserve(out.gpus.size());
            for (size_t k = 0; k < out.gpus.size(); ++k) {
                if (out.gpus[k].vendor_id == 0x10DE && k < matched.size() && !matched[k] &&
                    out.gpus[k].vram_used_bytes == 0 && out.gpus[k].utilization_percent < 0.01) {
                    continue;
                }
                cleaned.push_back(std::move(out.gpus[k]));
            }
            out.gpus = std::move(cleaned);
        }
    }

    // Discrete GPUs with largest VRAM first
    std::sort(out.gpus.begin(), out.gpus.end(), [](const GpuInfo& a, const GpuInfo& b) {
        return a.vram_total_bytes > b.vram_total_bytes;
    });
}

void HardwareMonitor::refresh_disk_metadata_if_needed() {
    const uint64_t now = GetTickCount64();
    if (!disk_meta_cache_.empty() && (now - last_disk_meta_tick_) < 60000ULL) {
        return;
    }
    last_disk_meta_tick_ = now;
}

void HardwareMonitor::sample_disks(HardwareSnapshot& out, bool read_sensors) {
    refresh_disk_metadata_if_needed();

    std::map<int, DiskInfo> by_index;

    auto ensure_disk = [&](int idx) -> DiskInfo& {
        auto it = by_index.find(idx);
        if (it != by_index.end()) return it->second;

        auto mit = disk_meta_cache_.find(idx);
        if (mit == disk_meta_cache_.end()) {
            StaticDiskMeta meta{};
            meta.index = idx;
            QueryPhysicalDiskStaticProps(idx, meta.model, meta.media_type, meta.bus_type);
            mit = disk_meta_cache_.emplace(idx, std::move(meta)).first;
        }
        DiskInfo d{};
        d.index = idx;
        d.model = mit->second.model;
        d.media_type = mit->second.media_type;
        d.bus_type = mit->second.bus_type;
        return by_index.emplace(idx, std::move(d)).first->second;
    };

    // 1. Collect PDH live metrics per PhysicalDisk index (and drive-letter map as non-admin fallback)
    std::unordered_map<wchar_t, int> pdh_letter_to_disk;
    if (pdh_primed_) {
        std::vector<wchar_t> inst_letters;
        ForEachPdhArrayItem(pdh_disk_time_, [&](std::wstring_view inst, double val) {
            int idx = -1;
            if (ParsePhysicalDiskInstance(inst, idx, inst_letters)) {
                ensure_disk(idx).active_percent = std::clamp(val, 0.0, 100.0);
                for (wchar_t ch : inst_letters) pdh_letter_to_disk[ch] = idx;
            }
        });
        ForEachPdhArrayItem(pdh_disk_read_, [&](std::wstring_view inst, double val) {
            int idx = -1;
            if (ParsePhysicalDiskInstance(inst, idx, inst_letters) && val > 0.0) {
                ensure_disk(idx).read_bytes_per_sec = static_cast<uint64_t>(val);
            }
        });
        ForEachPdhArrayItem(pdh_disk_write_, [&](std::wstring_view inst, double val) {
            int idx = -1;
            if (ParsePhysicalDiskInstance(inst, idx, inst_letters) && val > 0.0) {
                ensure_disk(idx).write_bytes_per_sec = static_cast<uint64_t>(val);
            }
        });
    }

    // 2. Enumerate fixed logical volumes and attach them to their physical disks
    wchar_t drives_buf[512]{};
    DWORD len = GetLogicalDriveStringsW(_countof(drives_buf) - 1, drives_buf);
    if (len > 0 && len < _countof(drives_buf)) {
        const wchar_t* p = drives_buf;
        while (*p) {
            std::wstring root(p);
            p += root.size() + 1;
            if (GetDriveTypeW(root.c_str()) != DRIVE_FIXED) continue;
            if (root.size() < 2) continue;

            wchar_t letter_w = static_cast<wchar_t>(std::towupper(root[0]));
            int disk_idx = ResolveVolumeDiskIndex(letter_w);
            if (disk_idx < 0) {
                if (auto it = pdh_letter_to_disk.find(letter_w); it != pdh_letter_to_disk.end()) {
                    disk_idx = it->second;
                }
            }
            if (disk_idx < 0) continue;

            DiskVolumeInfo vol{};
            vol.letter = std::string(1, static_cast<char>(letter_w)) + ":";

            ULARGE_INTEGER free_avail{}, total_b{}, free_b{};
            if (GetDiskFreeSpaceExW(root.c_str(), &free_avail, &total_b, &free_b)) {
                vol.total_bytes = total_b.QuadPart;
                vol.free_bytes = free_b.QuadPart;
                vol.used_bytes = total_b.QuadPart >= free_b.QuadPart
                                     ? (total_b.QuadPart - free_b.QuadPart)
                                     : 0;
            }

            wchar_t label_buf[128]{};
            wchar_t fs_buf[32]{};
            if (GetVolumeInformationW(root.c_str(), label_buf, _countof(label_buf), nullptr,
                                      nullptr, nullptr, fs_buf, _countof(fs_buf))) {
                vol.label = WideToUtf8(label_buf);
                vol.fs = WideToUtf8(fs_buf);
            }

            DiskInfo& disk = ensure_disk(disk_idx);
            disk.total_bytes += vol.total_bytes;
            disk.used_bytes += vol.used_bytes;
            disk.free_bytes += vol.free_bytes;
            if (!disk.letters.empty()) disk.letters += ", ";
            disk.letters += vol.letter;
            disk.volumes.push_back(std::move(vol));
        }
    }

    // 3. Finalize usage %, temperatures, and aggregate dashboard numbers
    for (auto& [idx, d] : by_index) {
        if (d.total_bytes > 0) {
            d.used_percent = std::clamp(
                (static_cast<double>(d.used_bytes) / static_cast<double>(d.total_bytes)) * 100.0,
                0.0, 100.0);
        }
        if (read_sensors) {
            int tc = 0;
            if (QueryPhysicalDiskTemperature(idx, tc)) {
                d.has_temp = true;
                d.temp_c = tc;
            }
        }
        if (d.active_percent > out.max_disk_active_percent) {
            out.max_disk_active_percent = d.active_percent;
        }
        out.total_disk_read_bps += d.read_bytes_per_sec;
        out.total_disk_write_bps += d.write_bytes_per_sec;
        if (d.media_type == "NVMe" || d.media_type == "SSD") {
            ++out.ssd_count;
        } else if (d.media_type == "HDD") {
            ++out.hdd_count;
        }
        out.disks.push_back(std::move(d));
    }

    // Sort: System drive (C:) first, then NVMe/SSD before HDD, then by disk index
    std::sort(out.disks.begin(), out.disks.end(), [](const DiskInfo& a, const DiskInfo& b) {
        const bool a_c = a.letters.find("C:") != std::string::npos;
        const bool b_c = b.letters.find("C:") != std::string::npos;
        if (a_c != b_c) return a_c;
        auto rank = [](const std::string& m) {
            if (m == "NVMe") return 0;
            if (m == "SSD") return 1;
            if (m == "HDD") return 2;
            return 3;
        };
        if (rank(a.media_type) != rank(b.media_type)) return rank(a.media_type) < rank(b.media_type);
        return a.index < b.index;
    });
}

void HardwareMonitor::sample_network(HardwareSnapshot& out) {
    PMIB_IF_TABLE2 table = nullptr;
    if (GetIfTable2(&table) != NO_ERROR || !table) return;

    LARGE_INTEGER now_li{};
    QueryPerformanceCounter(&now_li);
    const uint64_t now_qpc = static_cast<uint64_t>(now_li.QuadPart);

    std::unordered_map<uint64_t, PrevNetSample> next_prev;
    for (ULONG i = 0; i < table->NumEntries; ++i) {
        const MIB_IF_ROW2& row = table->Table[i];
        if (IsIgnoredNetAdapter(row)) continue;

        const uint64_t luid = row.InterfaceLuid.Value;
        const uint64_t rx = row.InOctets;
        const uint64_t tx = row.OutOctets;

        NetAdapterInfo na{};
        na.luid = luid;
        na.name = WideToUtf8(row.Alias);
        na.description = WideToUtf8(row.Description);
        na.media = (row.Type == IF_TYPE_IEEE80211) ? "Wi-Fi" : "Ethernet";
        na.link_speed_bps = std::max(row.ReceiveLinkSpeed, row.TransmitLinkSpeed);
        na.total_rx_bytes = rx;
        na.total_tx_bytes = tx;

        if (auto it = prev_net_.find(luid); it != prev_net_.end() && now_qpc > it->second.qpc) {
            double dt = static_cast<double>(now_qpc - it->second.qpc) / static_cast<double>(qpc_freq_);
            if (dt > 0.05) {
                uint64_t d_rx = rx >= it->second.rx_bytes ? (rx - it->second.rx_bytes) : 0;
                uint64_t d_tx = tx >= it->second.tx_bytes ? (tx - it->second.tx_bytes) : 0;
                na.rx_bytes_per_sec = static_cast<uint64_t>(static_cast<double>(d_rx) / dt);
                na.tx_bytes_per_sec = static_cast<uint64_t>(static_cast<double>(d_tx) / dt);
            }
        }

        next_prev[luid] = PrevNetSample{rx, tx, now_qpc};
        out.total_net_rx_bps += na.rx_bytes_per_sec;
        out.total_net_tx_bps += na.tx_bytes_per_sec;
        out.net_adapters.push_back(std::move(na));
    }

    prev_net_ = std::move(next_prev);
    FreeMibTable(table);

    std::sort(out.net_adapters.begin(), out.net_adapters.end(),
              [](const NetAdapterInfo& a, const NetAdapterInfo& b) {
                  const uint64_t a_sum = a.rx_bytes_per_sec + a.tx_bytes_per_sec;
                  const uint64_t b_sum = b.rx_bytes_per_sec + b.tx_bytes_per_sec;
                  if (a_sum != b_sum) return a_sum > b_sum;
                  return a.link_speed_bps > b.link_speed_bps;
              });
}

void HardwareMonitor::sample_power(HardwareSnapshot& out) {
    SYSTEM_POWER_STATUS sps{};
    if (!GetSystemPowerStatus(&sps)) return;
    out.power.ac_online = (sps.ACLineStatus != 0);
    const bool no_batt = (sps.BatteryFlag & 128) != 0 || sps.BatteryFlag == 255 ||
                         sps.BatteryLifePercent > 100;
    if (!no_batt) {
        out.power.has_battery = true;
        out.power.percent = static_cast<int>(sps.BatteryLifePercent);
        out.power.charging = (sps.BatteryFlag & 8) != 0;
        if (sps.BatteryLifeTime != static_cast<DWORD>(-1) && sps.BatteryLifeTime < 864000) {
            out.power.life_seconds = static_cast<int>(sps.BatteryLifeTime);
        }
    }
}

HardwareSnapshot HardwareMonitor::capture(const HardwareSampleOptions& opts) {
    HardwareSnapshot snap{};
    if (pdh_query_ && (opts.sample_gpu || opts.sample_disks || opts.sample_sensors)) {
        if (PdhCollectQueryData(static_cast<PDH_HQUERY>(pdh_query_)) == ERROR_SUCCESS) {
            pdh_primed_ = true;
        }
    }

    sample_cpu_and_memory(snap, opts.sample_sensors);

    if (opts.sample_gpu) {
        sample_gpus(snap, opts.sample_sensors);
    }
    if (opts.sample_disks) {
        sample_disks(snap, opts.sample_sensors);
    }
    if (opts.sample_network) {
        sample_network(snap);
    }
    sample_power(snap);
    return snap;
}

JsonValue HardwareMonitor::to_json(const HardwareSnapshot& hw) {
    JsonValue j = JsonValue::make_object();
    j.set("cpu_name", hw.cpu_name);
    j.set("cpu_clock_mhz", hw.cpu_clock_mhz);
    j.set("cpu_max_clock_mhz", hw.cpu_max_clock_mhz);
    j.set("has_cpu_temp", hw.has_cpu_temp);
    j.set("cpu_temp_c", hw.cpu_temp_c);
    j.set("cpu_temp_source", hw.cpu_temp_source);
    j.set("uptime_seconds", hw.uptime_seconds);
    j.set("commit_used_bytes", hw.commit_used_bytes);
    j.set("commit_limit_bytes", hw.commit_limit_bytes);

    j.set("max_disk_active_percent", hw.max_disk_active_percent);
    j.set("total_disk_read_bps", hw.total_disk_read_bps);
    j.set("total_disk_write_bps", hw.total_disk_write_bps);
    j.set("total_net_rx_bps", hw.total_net_rx_bps);
    j.set("total_net_tx_bps", hw.total_net_tx_bps);
    j.set("ssd_count", hw.ssd_count);
    j.set("hdd_count", hw.hdd_count);

    JsonValue gpus = JsonValue::make_array();
    for (const auto& g : hw.gpus) {
        JsonValue item = JsonValue::make_object();
        item.set("name", g.name);
        item.set("vendor", g.vendor);
        item.set("utilization_percent", g.utilization_percent);
        item.set("vram_used_bytes", g.vram_used_bytes);
        item.set("vram_total_bytes", g.vram_total_bytes);
        item.set("shared_total_bytes", g.shared_total_bytes);
        item.set("has_temp", g.has_temp);
        item.set("temp_c", g.temp_c);
        item.set("has_power", g.has_power);
        item.set("power_watts", g.power_watts);
        item.set("has_fan", g.has_fan);
        item.set("fan_percent", g.fan_percent);
        item.set("has_clock", g.has_clock);
        item.set("clock_mhz", g.clock_mhz);
        gpus.push_back(std::move(item));
    }
    j.set("gpus", std::move(gpus));

    JsonValue disks = JsonValue::make_array();
    for (const auto& d : hw.disks) {
        JsonValue item = JsonValue::make_object();
        item.set("index", d.index);
        item.set("model", d.model);
        item.set("media_type", d.media_type);
        item.set("bus_type", d.bus_type);
        item.set("letters", d.letters);
        item.set("active_percent", d.active_percent);
        item.set("read_bytes_per_sec", d.read_bytes_per_sec);
        item.set("write_bytes_per_sec", d.write_bytes_per_sec);
        item.set("total_bytes", d.total_bytes);
        item.set("used_bytes", d.used_bytes);
        item.set("free_bytes", d.free_bytes);
        item.set("used_percent", d.used_percent);
        item.set("has_temp", d.has_temp);
        item.set("temp_c", d.temp_c);

        JsonValue vols = JsonValue::make_array();
        for (const auto& v : d.volumes) {
            JsonValue vj = JsonValue::make_object();
            vj.set("letter", v.letter);
            vj.set("label", v.label);
            vj.set("fs", v.fs);
            vj.set("total_bytes", v.total_bytes);
            vj.set("used_bytes", v.used_bytes);
            vj.set("free_bytes", v.free_bytes);
            vols.push_back(std::move(vj));
        }
        item.set("volumes", std::move(vols));
        disks.push_back(std::move(item));
    }
    j.set("disks", std::move(disks));

    JsonValue nets = JsonValue::make_array();
    for (const auto& n : hw.net_adapters) {
        JsonValue item = JsonValue::make_object();
        item.set("name", n.name);
        item.set("description", n.description);
        item.set("media", n.media);
        item.set("link_speed_bps", n.link_speed_bps);
        item.set("rx_bytes_per_sec", n.rx_bytes_per_sec);
        item.set("tx_bytes_per_sec", n.tx_bytes_per_sec);
        item.set("total_rx_bytes", n.total_rx_bytes);
        item.set("total_tx_bytes", n.total_tx_bytes);
        nets.push_back(std::move(item));
    }
    j.set("net_adapters", std::move(nets));

    JsonValue pwr = JsonValue::make_object();
    pwr.set("has_battery", hw.power.has_battery);
    pwr.set("percent", hw.power.percent);
    pwr.set("charging", hw.power.charging);
    pwr.set("ac_online", hw.power.ac_online);
    pwr.set("life_seconds", hw.power.life_seconds);
    j.set("power", std::move(pwr));

    return j;
}

} // namespace procray
