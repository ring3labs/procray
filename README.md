<p align="center">
  <img src="assets/procray-banner.png" alt="ProcRay — Zero-bloat Windows process, file-lock & port X-ray" width="100%" />
</p>

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-fafafa?style=flat-square&labelColor=111115" alt="MIT License" /></a>
  <img src="https://img.shields.io/badge/platform-Windows%2010%2F11%20x64-38bdf8?style=flat-square&labelColor=111115" alt="Windows 10/11 x64" />
  <img src="https://img.shields.io/badge/binary-~1.0%20MB%20single%20.exe-10b981?style=flat-square&labelColor=111115" alt="1 MB Single EXE" />
  <img src="https://img.shields.io/badge/MCP-ready%20(stdio)-ff4d00?style=flat-square&labelColor=111115" alt="MCP Ready" />
</p>

<p align="center">
  <strong>Modern Windows replacement for scattered legacy diagnostic tools — in one ~1 MB native C++20 binary.</strong><br/>
  Instant file &amp; folder unlocker, TCP/UDP port radar, process &amp; freeze X-ray, CLI, and built-in MCP server for AI coding agents.
</p>

---

<p align="center">
  <img src="assets/ui-preview.png" alt="ProcRay Live Dark UI" width="100%" />
</p>

## Why ProcRay?

* **Built for weak PCs and heavy workloads:** One static **~1.0 MB** C++20 executable (`/MT` + `WebView2LoaderStatic.lib`) with **zero external DLLs**, zero Python/Node runtime, and zero 200 MB Electron overhead. Features a **native frameless Windows 11 titlebar** (DWM rounded corners, Aero Snap, integrated caption controls) and lives quietly in the **Windows System Tray** with **dynamic GDI tray icon modes** (`Logo`, `CPU Bar`, `CPU %`, `RAM %`, `GPU °C`, `CPU °C`), **live hover tooltip**, and auto-pause (`0.0%` background CPU on static logo).
* **Customizable Hardware Telemetry (CPU °C, GPU, SSD / NVMe / HDD, Network, Power):** Pure user-mode hardware monitoring via DXGI 1.4, PDH, Storage IOCTLs (`NVMe`/`SSD`/`HDD` seek-penalty detection), `GetIfTable2`, optional runtime NVML (`°C`, `W`, `Fan %`, `MHz`), and **hybrid Ring 3 CPU temperature** (`HWiNFO → Core Temp → LHM/OHM WMI → ACPI` fallback, zero kernel drivers). Includes a dedicated **Hardware** tab, prominent color-coded **CPU / GPU / Disk temperature badges**, and **11 customizable top-bar KPI widgets** configurable in **Settings → Hardware &amp; Widgets**.
* **Dedicated Settings Page (`Ctrl+,`):** Full desktop preferences persisted in `%LOCALAPPDATA%\ProcRay\settings.json` — **Windows Autostart** (`HKCU\...\Run` with `--tray` silent startup option), configurable **Close/Minimize to Tray**, **Always on Top**, **Window Bounds Memory**, **Dark / Light / Auto (live Windows theme sync)** with native DWM titlebar sync, **6 Languages + System Auto** (`EN`, `RU`, `UK`, `DE`, `ES`, `ZH`) across UI, tray menu & native dialogs, compact table density, and configurable kill confirmation.
* **Built-In SHA-256 Verified Auto-Updater &amp; Notifications:** Checks official GitHub Releases over HTTPS (`WinHTTP`), cryptographically verifies `procray.exe` against `SHA256SUMS.txt` using Windows CNG `BCrypt`, and performs an atomic zero-script binary swap & relaunch (with automatic UAC handoff if installed in `Program Files`). Features **full 6-language localization** (including error codes and bilingual release notes), a **persistent in-app update notification card** with live download progress, and **native Windows tray balloon alerts** when running in background.
* **Instant File & Folder Unlocker:** Uses the official Windows **Restart Manager API** (`RmGetList`) combined with running executable & loaded DLL prefix scanning — drop any locked file or stuck `build/` folder to find and release every holding process in milliseconds.
* **Port & Socket Radar (IPv4 + IPv6):** Queries `GetExtendedTcpTable` and `GetExtendedUdpTable` across TCP/UDP to see who owns port `3000`, `5432`, or `8080`, with 1-click **Free Port**.
* **Process & Freeze X-Ray:** Native `.exe` app icons (cached via Windows WIC), live CPU %, real Private RAM, Disk I/O B/s, automatic hung GUI detection (`IsHungAppWindow`), Privacy Mode path masking, and a slide-out **Deep X-Ray Drawer** listing full paths, open ports, and loaded `.dll` modules.
* **Safety First:** Built-in critical Windows process guard blocks accidental termination of `System` (PID 4), `csrss.exe`, `lsass.exe`, `services.exe`, `dwm.exe`, and `wininit.exe`, paired with **2-click inline `Confirm?`** buttons and 1-click **Run as Admin** elevation.
* **Native AI Agent MCP Server (`--mcp`):** Plug the exact same `.exe` directly into **Claude Code, Cursor, Antigravity, or Windsurf** so your coding agent can diagnose stuck ports, locked build folders, and runaway memory leaks itself.

---

## 3 Ways to Run `procray.exe`

### 1. Interactive Native GUI
Double-click `procray.exe` — launches directly with zero console window flash, Per-Monitor V2 High-DPI rendering, `Ctrl+K` instant filtering, and native Windows file/folder pickers.

### 2. Fast CLI & Automation (`--json`)
```powershell
# Top 15 processes sorted by Private RAM
procray.exe ps --top 15 --sort ram --json | Out-Host

# Live GPU, SSD/NVMe/HDD, Network, CPU & Power telemetry
procray.exe hw --json | Out-Host

# Find who owns port 3000
procray.exe port 3000 --json | Out-Host

# Find what locked a file or entire build directory
procray.exe lock "D:\my-app\build" --json | Out-Host

# Deep X-ray of a PID (memory, I/O, open ports, loaded DLLs)
procray.exe inspect 1234 --json | Out-Host

# Safely terminate a non-critical process
procray.exe kill 1234 --json | Out-Host

# Check GitHub Releases for a newer version
procray.exe update --check --json | Out-Host
```

### 3. Model Context Protocol (MCP) for AI Coding Agents
Add `procray.exe` to your MCP client configuration (Claude Code, Cursor, Windsurf, Antigravity):

```json
{
  "mcpServers": {
    "procray": {
      "command": "C:\\Tools\\procray.exe",
      "args": ["--mcp"]
    }
  }
}
```

**Built-in MCP Tools:**
| Tool | Description |
| :--- | :--- |
| `get_system_overview` | Live CPU %, physical RAM usage, hung GUI alerts, and top 10 consumers |
| `get_hardware_telemetry` | Live GPUs (load, VRAM, temp/power/fan/clock), SSD/NVMe/HDD drives, network & power |
| `list_processes` | Filter & sort running processes by `cpu`, `ram`, `io`, `pid`, or `name` |
| `find_port_owner` | Resolve owning PID & binary for any TCP/UDP IPv4/IPv6 port |
| `find_file_locks` | Restart Manager + loaded module scan for locked files or folders |
| `inspect_process` | Full X-ray of a PID: path, memory breakdown, Disk I/O, ports, and DLLs |
| `kill_process` | Guarded termination (blocks critical Windows OS processes) |

---

## Build from Source

Requires **Windows 10/11 x64** and **Visual Studio 2022 Build Tools** (Desktop development with C++). No manual SDK downloads required — `build.ps1` fetches the official `Microsoft.Web.WebView2` NuGet package into `build/deps/` automatically.

```powershell
git clone https://github.com/ring3labs/procray.git
cd procray
.\build.ps1
```

Output: `build\procray.exe` (single standalone portable executable, static CRT `/MT`, zero external `.dll` dependencies).

### Run the Automated Integration Test Suite
```powershell
python tests\verify_procray.py
```

Verifies real live process telemetry, bound TCP socket ownership, exclusive file & directory locking + unlocking, critical PID 4 termination protection, JSON-RPC 2.0 MCP stdio protocol, and live WebView2 rendering.

### Security, Checksums & Windows SmartScreen

* **Unsigned Open-Source Binary:** Like most independent open-source Windows binaries, `procray.exe` does not carry a paid EV code-signing certificate. On first launch, Windows SmartScreen may show *"Windows protected your PC"* — click **More info → Run anyway**, or build locally from source in 15 seconds using `.\build.ps1`.
* **Reproducible GitHub Actions Releases:** Every official `procray.exe` and `SHA256SUMS.txt` in [Releases](https://github.com/ring3labs/procray/releases) is built directly from public source on GitHub-hosted `windows-latest` runners. Verify locally with:
  ```powershell
  Get-FileHash .\procray.exe -Algorithm SHA256
  ```
* **Pure User-Mode (`Ring 3`):** No kernel drivers (`.sys`), no telemetry, and no network traffic except optional GitHub Releases update checks (can be turned off in Settings).

---

<p align="center">
  <img src="assets/ring3labs-logo.png" alt="ring3labs" width="44" /><br/>
  Built with care by <a href="https://github.com/ring3labs"><strong>ring3labs</strong></a> · <a href="https://ring3labs.dev">ring3labs.dev</a> · MIT License
</p>
