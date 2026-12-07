#pragma once

#include <string>

namespace procray {

inline std::string BuildUiHtml() {
    static constexpr const char* kHeadCss = R"CSS(<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<title>ProcRay</title>
<style>
:root {
  --bg: #09090B;
  --surface: #111115;
  --surface-2: #16161C;
  --surface-hover: #1B1B22;
  --border: #1F1F26;
  --border-strong: #2E2E38;
  --text: #FAFAFA;
  --text-2: #A1A1AA;
  --text-3: #71717A;
  --accent: #FAFAFA;
  --cyan: #38BDF8;
  --emerald: #10B981;
  --amber: #F59E0B;
  --danger: #FF4D00;
  --danger-soft: rgba(255, 77, 0, 0.14);
  --cyan-soft: rgba(56, 189, 248, 0.12);
  --emerald-soft: rgba(16, 185, 129, 0.12);
  --mono: 'Cascadia Mono', 'JetBrains Mono', Consolas, monospace;
  --sans: 'Segoe UI', Inter, system-ui, -apple-system, sans-serif;
}
* { box-sizing: border-box; margin: 0; padding: 0; }
html, body {
  height: 100%; background: var(--bg); color: var(--text);
  font-family: var(--sans); font-size: 13px; line-height: 1.45;
  overflow: hidden; user-select: none;
  -webkit-font-smoothing: antialiased;
}
::-webkit-scrollbar { width: 8px; height: 8px; }
::-webkit-scrollbar-track { background: transparent; }
::-webkit-scrollbar-thumb { background: #26262F; border-radius: 4px; }
::-webkit-scrollbar-thumb:hover { background: #383846; }

.app { display: flex; flex-direction: column; height: 100vh; }

/* Top Header */
.topbar {
  height: 52px; padding: 0 20px; border-bottom: 1px solid var(--border);
  display: flex; align-items: center; justify-content: space-between; gap: 16px;
  background: rgba(11, 11, 14, 0.92);
}
.brand { display: flex; align-items: center; gap: 10px; }
.brand-name { font-size: 15px; font-weight: 600; letter-spacing: -0.02em; }
.brand-org {
  font-family: var(--mono); font-size: 11px; color: var(--text-3);
  border-left: 1px solid var(--border-strong); padding-left: 10px;
}
.badge {
  font-family: var(--mono); font-size: 10.5px; font-weight: 600;
  padding: 2px 7px; border-radius: 5px; letter-spacing: 0.04em;
  border: 1px solid var(--border-strong); color: var(--text-2); background: var(--surface);
}
.badge.admin { color: var(--emerald); border-color: rgba(16,185,129,0.3); background: var(--emerald-soft); }
.badge.elevate-btn { cursor: pointer; transition: all .12s; }
.badge.elevate-btn:hover { color: var(--text); border-color: #4A4A5A; background: var(--surface-2); }
.badge.hung { color: var(--danger); border-color: rgba(255,77,0,0.35); background: var(--danger-soft); }
.proc-cell { display: flex; align-items: center; gap: 10px; min-width: 0; }
.proc-ico { width: 18px; height: 18px; border-radius: 4px; flex-shrink: 0; object-fit: contain; display: block; }
.proc-ico-fb {
  width: 18px; height: 18px; border-radius: 4px; flex-shrink: 0;
  background: #1A1A22; border: 1px solid #2A2A35; display: inline-flex;
  align-items: center; justify-content: center; color: #71717A; font-family: var(--mono); font-size: 9px;
}
.proc-meta { min-width: 0; flex: 1; }
.btn.danger.armed { background: var(--danger); color: #FFFFFF; border-color: var(--danger); font-weight: 600; }

.top-controls { display: flex; align-items: center; gap: 10px; }
.cadence {
  display: inline-flex; background: var(--surface); border: 1px solid var(--border);
  border-radius: 7px; padding: 2px; gap: 2px;
}
.cadence button {
  background: transparent; border: none; color: var(--text-3); cursor: pointer;
  font-family: var(--mono); font-size: 11px; padding: 3px 8px; border-radius: 5px;
  transition: all .12s ease;
}
.cadence button:hover { color: var(--text); }
.cadence button.active { background: var(--surface-2); color: var(--text); box-shadow: inset 0 0 0 1px var(--border-strong); }

/* KPI Strip */
.kpi-strip {
  display: grid; grid-template-columns: repeat(4, 1fr); gap: 12px;
  padding: 14px 20px 10px;
}
.kpi {
  background: var(--surface); border: 1px solid var(--border); border-radius: 10px;
  padding: 12px 14px; display: flex; align-items: center; justify-content: space-between;
  gap: 10px; min-height: 76px; transition: border-color .15s;
}
.kpi:hover { border-color: var(--border-strong); }
.kpi-label {
  font-family: var(--mono); font-size: 10.5px; color: var(--text-3);
  text-transform: uppercase; letter-spacing: 0.08em; margin-bottom: 4px;
}
.kpi-val {
  font-family: var(--mono); font-size: 21px; font-weight: 600;
  font-variant-numeric: tabular-nums; letter-spacing: -0.03em;
}
.kpi-sub { font-size: 11.5px; color: var(--text-3); margin-top: 2px; font-variant-numeric: tabular-nums; }
.spark { width: 108px; height: 42px; flex-shrink: 0; }

/* Navigation + Search bar */
.toolbar {
  padding: 6px 20px 12px; display: flex; align-items: center;
  justify-content: space-between; gap: 12px; border-bottom: 1px solid var(--border);
}
.tabs { display: inline-flex; gap: 4px; background: var(--surface); border: 1px solid var(--border); padding: 3px; border-radius: 8px; }
.tab {
  background: transparent; border: none; color: var(--text-2); cursor: pointer;
  padding: 6px 13px; border-radius: 6px; font-size: 12.5px; font-weight: 500;
  display: inline-flex; align-items: center; gap: 7px; transition: all .12s;
}
.tab:hover { color: var(--text); }
.tab.active { background: #202028; color: var(--text); box-shadow: inset 0 0 0 1px #2F2F3B; }
.tab .count { font-family: var(--mono); font-size: 11px; color: var(--text-3); }

.search-wrap { position: relative; width: 320px; }
.search-input {
  width: 100%; height: 34px; padding: 0 54px 0 12px; border-radius: 8px;
  background: var(--surface); border: 1px solid var(--border); color: var(--text);
  font-size: 12.5px; outline: none; transition: border-color .15s;
}
.search-input:focus { border-color: #4A4A5A; }
.search-kbd {
  position: absolute; right: 8px; top: 50%; transform: translateY(-50%);
  font-family: var(--mono); font-size: 10.5px; color: var(--text-3);
  background: var(--surface-2); border: 1px solid var(--border-strong);
  padding: 1px 6px; border-radius: 4px; pointer-events: none;
}

/* Main Content Area */
.main { flex: 1; display: flex; overflow: hidden; position: relative; }
.view { flex: 1; display: none; flex-direction: column; overflow: hidden; }
.view.active { display: flex; }

/* Tables */
.table-wrap { flex: 1; overflow-y: auto; }
table { width: 100%; border-collapse: collapse; table-layout: fixed; }
thead th {
  position: sticky; top: 0; z-index: 2; background: #0C0C0F;
  border-bottom: 1px solid var(--border); padding: 9px 14px; text-align: left;
  font-family: var(--mono); font-size: 11px; font-weight: 500; color: var(--text-3);
  text-transform: uppercase; letter-spacing: 0.06em; cursor: pointer;
}
thead th:hover { color: var(--text); }
thead th.sorted { color: var(--text); }
thead th.num, tbody td.num { text-align: right; font-variant-numeric: tabular-nums; font-family: var(--mono); }
tbody tr {
  border-bottom: 1px solid #15151B; cursor: pointer; transition: background .08s;
}
tbody tr:hover { background: var(--surface-hover); }
tbody tr.selected { background: #1D1D26; }
tbody td { padding: 8px 14px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; vertical-align: middle; }
.proc-name { font-weight: 500; color: var(--text); }
.proc-path { font-size: 11px; color: var(--text-3); margin-top: 1px; overflow: hidden; text-overflow: ellipsis; }

.bar-cell { display: inline-flex; align-items: center; gap: 8px; justify-content: flex-end; width: 100%; }
.mini-bar { width: 46px; height: 5px; background: #1D1D24; border-radius: 3px; overflow: hidden; flex-shrink: 0; }
.mini-fill { height: 100%; background: var(--text); border-radius: 3px; }
.mini-fill.high { background: var(--danger); }
.mini-fill.med { background: var(--amber); }
.mini-fill.ram { background: var(--cyan); }

.pill {
  display: inline-flex; align-items: center; gap: 5px; padding: 2px 7px;
  border-radius: 5px; font-family: var(--mono); font-size: 10.5px; font-weight: 600;
}
.pill.ok { color: var(--emerald); background: var(--emerald-soft); }
.pill.frozen { color: var(--danger); background: var(--danger-soft); }
.pill.estab { color: var(--cyan); background: var(--cyan-soft); }
.pill.muted { color: var(--text-2); background: var(--surface-2); }

/* Buttons */
.btn {
  display: inline-flex; align-items: center; justify-content: center; gap: 6px;
  height: 32px; padding: 0 12px; border-radius: 7px; font-size: 12.5px; font-weight: 500;
  border: 1px solid var(--border-strong); background: var(--surface-2); color: var(--text);
  cursor: pointer; transition: all .12s;
}
.btn:hover { background: #23232D; border-color: #3E3E4E; }
.btn.primary { background: #FAFAFA; color: #09090B; border-color: #FAFAFA; font-weight: 600; }
.btn.primary:hover { background: #E4E4E7; }
.btn.danger { color: #FF6B3D; border-color: rgba(255,77,0,0.35); background: rgba(255,77,0,0.08); }
.btn.danger:hover { background: rgba(255,77,0,0.2); }
.btn.sm { height: 26px; padding: 0 9px; font-size: 11.5px; }
.btn:disabled { opacity: 0.35; cursor: not-allowed; }
)CSS";

    static constexpr const char* kHeadCss2 = R"CSS(
/* Drawer (Process Deep X-Ray) */
.drawer {
  width: 390px; border-left: 1px solid var(--border); background: #0D0D11;
  display: none; flex-direction: column; overflow: hidden; flex-shrink: 0;
}
.drawer.open { display: flex; }
.drawer-hdr {
  padding: 14px 16px; border-bottom: 1px solid var(--border);
  display: flex; align-items: flex-start; justify-content: space-between; gap: 10px;
}
.drawer-title { font-size: 15px; font-weight: 600; word-break: break-all; }
.drawer-sub { font-family: var(--mono); font-size: 11px; color: var(--text-3); margin-top: 2px; }
.drawer-body { flex: 1; overflow-y: auto; padding: 14px 16px; display: flex; flex-direction: column; gap: 14px; }
.d-grid { display: grid; grid-template-columns: 1fr 1fr; gap: 8px; }
.d-card { background: var(--surface); border: 1px solid var(--border); border-radius: 8px; padding: 9px 11px; }
.d-label { font-family: var(--mono); font-size: 10px; color: var(--text-3); text-transform: uppercase; letter-spacing: 0.06em; }
.d-val { font-family: var(--mono); font-size: 13.5px; font-weight: 600; margin-top: 2px; }
.d-path {
  font-family: var(--mono); font-size: 11px; color: var(--text-2); background: var(--surface);
  border: 1px solid var(--border); border-radius: 7px; padding: 8px 10px;
  word-break: break-all; user-select: text;
}
.d-actions { display: flex; gap: 8px; flex-wrap: wrap; }
.sec-title {
  font-family: var(--mono); font-size: 11px; color: var(--text-3);
  text-transform: uppercase; letter-spacing: 0.07em; margin-bottom: 6px;
}
.mod-list {
  display: flex; flex-direction: column; gap: 4px; max-height: 240px; overflow-y: auto;
  background: var(--surface); border: 1px solid var(--border); border-radius: 8px; padding: 8px;
}
.mod-item {
  font-family: var(--mono); font-size: 11px; color: var(--text-2);
  padding: 3px 5px; border-radius: 4px; overflow: hidden; text-overflow: ellipsis; white-space: nowrap;
}
.mod-item:hover { background: var(--surface-2); color: var(--text); }

/* Lock Unlocker & MCP views */
.panel-pad { padding: 18px 20px; overflow-y: auto; flex: 1; display: flex; flex-direction: column; gap: 16px; }
.lock-bar {
  background: var(--surface); border: 1px dashed var(--border-strong); border-radius: 12px;
  padding: 18px; display: flex; flex-direction: column; gap: 12px;
}
.lock-row { display: flex; gap: 8px; align-items: center; }
.text-input {
  flex: 1; height: 36px; padding: 0 12px; border-radius: 8px; background: var(--bg);
  border: 1px solid var(--border-strong); color: var(--text); font-family: var(--mono);
  font-size: 12px; outline: none;
}
.text-input:focus { border-color: #525264; }
.holder-card {
  background: var(--surface); border: 1px solid var(--border); border-radius: 10px;
  padding: 13px 16px; display: flex; align-items: center; justify-content: space-between; gap: 14px;
}
.empty-box {
  padding: 34px 20px; text-align: center; color: var(--text-3);
  background: var(--surface); border: 1px solid var(--border); border-radius: 10px;
}

/* Port Filter Strip */
.subbar {
  padding: 10px 20px; display: flex; align-items: center; justify-content: space-between;
  gap: 12px; background: #0C0C0F; border-bottom: 1px solid var(--border);
}
.chips { display: flex; gap: 6px; }
.chip {
  background: var(--surface); border: 1px solid var(--border); color: var(--text-2);
  padding: 4px 11px; border-radius: 6px; font-size: 12px; cursor: pointer;
}
.chip.active { background: #202028; color: var(--text); border-color: #3A3A48; }

/* MCP View */
.mcp-grid { display: grid; grid-template-columns: 1.15fr 0.85fr; gap: 16px; }
.code-card {
  background: var(--surface); border: 1px solid var(--border); border-radius: 10px;
  overflow: hidden; display: flex; flex-direction: column;
}
.code-hdr {
  padding: 10px 14px; border-bottom: 1px solid var(--border);
  display: flex; align-items: center; justify-content: space-between;
  font-family: var(--mono); font-size: 11.5px; color: var(--text-2);
}
pre.code {
  padding: 14px; font-family: var(--mono); font-size: 11.8px; color: #E4E4E7;
  overflow-x: auto; user-select: text; line-height: 1.55; margin: 0;
}
.tool-item {
  background: var(--surface); border: 1px solid var(--border); border-radius: 8px;
  padding: 10px 12px;
}
.tool-name { font-family: var(--mono); font-size: 12px; color: var(--cyan); font-weight: 600; }
.tool-desc { font-size: 12px; color: var(--text-2); margin-top: 3px; }

.toast {
  position: fixed; bottom: 18px; right: 20px; z-index: 99;
  background: #1C1C24; border: 1px solid var(--border-strong); color: var(--text);
  padding: 9px 14px; border-radius: 8px; font-size: 12.5px;
  opacity: 0; transform: translateY(8px); pointer-events: none; transition: all .18s;
}
.toast.show { opacity: 1; transform: translateY(0); }
.toast.err { border-color: rgba(255,77,0,0.5); color: #FF8559; }
</style>
</head>
)CSS";

    static constexpr const char* kBodyHtml = R"HTML(<body>
<div class="app">
  <header class="topbar">
    <div class="brand">
      <!-- ProcRay Linear Sliced P mark -->
      <svg width="24" height="24" viewBox="0 0 1024 1024" aria-hidden="true">
        <defs>
          <clipPath id="pTop"><rect x="-100" y="-100" width="1224" height="632" transform="rotate(-35 512 512)"/></clipPath>
          <clipPath id="pMid"><rect x="-100" y="564" width="1224" height="82" transform="rotate(-35 512 512)"/></clipPath>
          <clipPath id="pBot"><rect x="-100" y="680" width="1224" height="380" transform="rotate(-35 512 512)"/></clipPath>
        </defs>
        <rect x="32" y="32" width="960" height="960" rx="224" fill="#18181F" stroke="#2C2C38" stroke-width="24"/>
        <g transform="translate(81.92 81.92) scale(0.84)">
          <path fill="#FAFAFA" fill-rule="evenodd" d="M 264 184 L 532 184 A 228 228 0 0 1 532 640 L 396 640 L 396 840 L 264 840 Z M 396 316 L 396 508 L 532 508 A 96 96 0 0 0 532 316 Z" clip-path="url(#pTop)"/>
          <path fill="#B4B4BE" fill-rule="evenodd" d="M 264 184 L 532 184 A 228 228 0 0 1 532 640 L 396 640 L 396 840 L 264 840 Z M 396 316 L 396 508 L 532 508 A 96 96 0 0 0 532 316 Z" clip-path="url(#pMid)"/>
          <path fill="#686875" fill-rule="evenodd" d="M 264 184 L 532 184 A 228 228 0 0 1 532 640 L 396 640 L 396 840 L 264 840 Z M 396 316 L 396 508 L 532 508 A 96 96 0 0 0 532 316 Z" clip-path="url(#pBot)"/>
        </g>
      </svg>
      <span class="brand-name">ProcRay</span>
      <span class="badge" id="verBadge">v1.1.0</span>
      <span class="brand-org">ring3labs</span>
    </div>
    <div class="top-controls">
      <button type="button" class="badge elevate-btn" id="privBadge" title="Click to restart ProcRay as Administrator">Run as Admin ↑</button>
      <span class="badge hung" id="hungBadge" style="display:none">0 FROZEN</span>
      <button class="btn sm" id="btnHideTray" title="Hide ProcRay to Windows System Tray (0% background CPU)">↓ Tray</button>
      <button class="btn sm" id="btnPrivacy" title="Mask Windows username in file paths (great for screenshots &amp; streams)">Privacy</button>
      <div class="cadence" title="Refresh interval (auto-pauses when minimized)">
        <button data-ms="1000">1s</button>
        <button data-ms="2000" class="active">2s</button>
        <button data-ms="5000">5s</button>
        <button data-ms="0">Pause</button>
      </div>
    </div>
  </header>

  <section class="kpi-strip">
    <div class="kpi">
      <div>
        <div class="kpi-label">CPU Load</div>
        <div class="kpi-val" id="kpiCpu">--%</div>
        <div class="kpi-sub" id="kpiCores">-- logical cores</div>
      </div>
      <svg class="spark" id="sparkCpu" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi">
      <div>
        <div class="kpi-label">Physical RAM</div>
        <div class="kpi-val" id="kpiRam">--%</div>
        <div class="kpi-sub" id="kpiRamSub">-- / -- GB</div>
      </div>
      <svg class="spark" id="sparkRam" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi">
      <div>
        <div class="kpi-label">Processes</div>
        <div class="kpi-val" id="kpiProcs">--</div>
        <div class="kpi-sub" id="kpiHungSub">All GUI apps responsive</div>
      </div>
    </div>
    <div class="kpi" style="cursor:pointer" id="kpiPortsCard">
      <div>
        <div class="kpi-label">Listening Ports</div>
        <div class="kpi-val" id="kpiPorts">--</div>
        <div class="kpi-sub">Click to open Port Radar →</div>
      </div>
    </div>
  </section>

  <nav class="toolbar">
    <div class="tabs">
      <button class="tab active" data-tab="processes">Processes <span class="count" id="tabProcCount"></span></button>
      <button class="tab" data-tab="locks">File Unlocker</button>
      <button class="tab" data-tab="ports">Port Radar <span class="count" id="tabPortCount"></span></button>
      <button class="tab" data-tab="mcp">AI / MCP</button>
    </div>
    <div class="search-wrap">
      <input class="search-input" id="globalSearch" type="text" placeholder="Filter process, PID, port, or path...">
      <span class="search-kbd">Ctrl K</span>
    </div>
  </nav>

  <main class="main">
    <!-- TAB 1: PROCESSES -->
    <section class="view active" id="view-processes">
      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th style="width:36%" data-sort="name">Process</th>
              <th style="width:9%" class="num" data-sort="pid">PID</th>
              <th style="width:15%" class="num sorted" data-sort="cpu">CPU %</th>
              <th style="width:17%" class="num" data-sort="ram">Private RAM</th>
              <th style="width:11%" class="num" data-sort="io">Disk I/O</th>
              <th style="width:12%">Status</th>
            </tr>
          </thead>
          <tbody id="procBody"></tbody>
        </table>
      </div>
    </section>

    <!-- TAB 2: FILE UNLOCKER -->
    <section class="view" id="view-locks">
      <div class="panel-pad">
        <div class="lock-bar">
          <div style="display:flex;justify-content:space-between;align-items:center">
            <div>
              <div style="font-size:14px;font-weight:600">Who holds a lock on this file or folder?</div>
              <div style="font-size:12px;color:var(--text-3);margin-top:2px">Uses Windows Restart Manager + loaded module prefix scan. Drop any file/folder onto the window or pick below.</div>
            </div>
          </div>
          <div class="lock-row">
            <input class="text-input" id="lockPathInput" placeholder="e.g. D:\project\build or C:\temp\locked.db">
            <button class="btn" id="btnPickFile">Pick File</button>
            <button class="btn" id="btnPickFolder">Pick Folder</button>
            <button class="btn primary" id="btnScanLocks">Scan Locks</button>
          </div>
        </div>
        <div id="lockSummary" style="font-family:var(--mono);font-size:11.5px;color:var(--text-3)"></div>
        <div id="lockResults" style="display:flex;flex-direction:column;gap:8px">
          <div class="empty-box">Choose or drop a file or build folder to find every process holding it open.</div>
        </div>
      </div>
    </section>

    <!-- TAB 3: PORT RADAR -->
    <section class="view" id="view-ports">
      <div class="subbar">
        <div class="chips">
          <button class="chip active" data-pfilter="listen">Listening</button>
          <button class="chip" data-pfilter="estab">Established</button>
          <button class="chip" data-pfilter="all">All Sockets</button>
        </div>
        <button class="btn sm" id="btnRefreshPorts">Refresh Ports</button>
      </div>
      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th style="width:9%">Proto</th>
              <th style="width:23%">Local Endpoint</th>
              <th style="width:21%">Remote</th>
              <th style="width:13%">State</th>
              <th style="width:22%">Process / PID</th>
              <th style="width:12%" class="num">Action</th>
            </tr>
          </thead>
          <tbody id="portBody"></tbody>
        </table>
      </div>
    </section>

    <!-- TAB 4: AI / MCP -->
    <section class="view" id="view-mcp">
      <div class="panel-pad">
        <div class="mcp-grid">
          <div style="display:flex;flex-direction:column;gap:12px">
            <div class="code-card">
              <div class="code-hdr">
                <span>MCP SERVER CONFIG (Claude Code · Cursor · Antigravity)</span>
                <button class="btn sm primary" id="btnCopyMcp">Copy JSON</button>
              </div>
              <pre class="code" id="mcpConfigCode"></pre>
            </div>
            <div class="code-card">
              <div class="code-hdr">
                <span>CLI CHEAT-SHEET</span>
                <button class="btn sm" id="btnCopyCli">Copy</button>
              </div>
              <pre class="code" id="cliCheatCode">procray ps --top 15 --sort ram
procray port 3000 --json
procray lock "D:\my-app\build" --json
procray inspect 1234 --json
procray --mcp</pre>
            </div>
          </div>
          <div style="display:flex;flex-direction:column;gap:8px">
            <div class="sec-title">6 Built-In MCP Tools (Zero External Deps)</div>
            <div class="tool-item"><div class="tool-name">get_system_overview</div><div class="tool-desc">Live CPU %, RAM usage, hung GUI alerts, and top 10 consumers.</div></div>
            <div class="tool-item"><div class="tool-name">list_processes</div><div class="tool-desc">Filter and sort processes by CPU, private RAM, or Disk I/O.</div></div>
            <div class="tool-item"><div class="tool-name">find_port_owner</div><div class="tool-desc">Resolve which PID owns any TCP/UDP port (IPv4 & IPv6).</div></div>
            <div class="tool-item"><div class="tool-name">find_file_locks</div><div class="tool-desc">Restart Manager + module scan for locked files or build folders.</div></div>
            <div class="tool-item"><div class="tool-name">inspect_process</div><div class="tool-desc">Deep X-ray of a PID: full path, memory, I/O, open ports, DLLs.</div></div>
            <div class="tool-item"><div class="tool-name">kill_process</div><div class="tool-desc">Guarded termination (critical Windows system PIDs are blocked).</div></div>
          </div>
        </div>
      </div>
    </section>

    <!-- RIGHT DRAWER: DEEP X-RAY -->
    <aside class="drawer" id="drawer">
      <div class="drawer-hdr">
        <div>
          <div class="drawer-title" id="dName">--</div>
          <div class="drawer-sub" id="dPid">PID --</div>
        </div>
        <button class="btn sm" id="btnCloseDrawer">✕</button>
      </div>
      <div class="drawer-body" id="drawerBody"></div>
    </aside>
  </main>
</div>
<div class="toast" id="toast"></div>
)HTML";

    static constexpr const char* kScriptJs1 = R"JS(<script>
(() => {
  const send = (obj) => window.chrome?.webview?.postMessage(obj);
  const $ = (id) => document.getElementById(id);
  const esc = (s) => String(s ?? '').replace(/[&<>"']/g, (c) => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));

  const state = {
    tab: 'processes',
    sortBy: 'cpu',
    filter: '',
    portFilter: 'listen',
    pollMs: 2000,
    minimized: false,
    privacy: false,
    isElevated: false,
    selectedPid: null,
    exePath: 'procray.exe',
    icons: Object.create(null),
    armedPid: null,
    armedTimer: null,
    cpuHist: [],
    ramHist: [],
    allPorts: [],
    timer: null,
  };

  function maskPath(p) {
    if (!p) return '';
    if (!state.privacy) return p;
    return String(p).replace(/^([A-Za-z]:\\Users\\)([^\\]+)/i, '$1dev');
  }

  function iconHtml(exePath) {
    const key = exePath ? String(exePath).toLowerCase() : '';
    const src = key ? state.icons[key] : '';
    if (src) return `<img class="proc-ico" src="${src}" alt="">`;
    return `<span class="proc-ico-fb" aria-hidden="true">▪</span>`;
  }

  function mergeIcons(map) {
    if (!map || typeof map !== 'object') return;
    for (const [k, v] of Object.entries(map)) {
      if (v) state.icons[k] = v;
    }
  }

  function fmtBytes(b) {
    if (!b || b <= 0) return '0 B';
    if (b >= 1073741824) return (b / 1073741824).toFixed(2) + ' GB';
    if (b >= 1048576) return (b / 1048576).toFixed(1) + ' MB';
    if (b >= 1024) return (b / 1024).toFixed(0) + ' KB';
    return b + ' B';
  }

  let toastTimer = null;
  function showToast(msg, isErr = false) {
    const el = $('toast');
    el.textContent = msg;
    el.className = 'toast show' + (isErr ? ' err' : '');
    clearTimeout(toastTimer);
    toastTimer = setTimeout(() => el.classList.remove('show'), 2600);
  }

  function renderSpark(svgId, data, stroke) {
    const svg = $(svgId);
    if (!data.length) { svg.innerHTML = ''; return; }
    const w = 108, h = 42, pad = 3;
    const pts = data.map((v, i) => {
      const x = data.length === 1 ? w : (i / (data.length - 1)) * w;
      const y = h - pad - (Math.max(0, Math.min(100, v)) / 100) * (h - pad * 2);
      return `${x.toFixed(1)},${y.toFixed(1)}`;
    });
    const area = `0,${h} ${pts.join(' ')} ${w},${h}`;
    svg.innerHTML = `<polygon points="${area}" fill="${stroke}" fill-opacity="0.11"/>` +
      `<polyline points="${pts.join(' ')}" fill="none" stroke="${stroke}" stroke-width="1.75" stroke-linejoin="round" stroke-linecap="round"/>`;
  }

  function updateMcpConfig() {
    const escaped = state.exePath.replace(/\\/g, '\\\\');
    const cfg = {
      mcpServers: {
        procray: {
          command: state.exePath,
          args: ['--mcp']
        }
      }
    };
    $('mcpConfigCode').textContent = JSON.stringify(cfg, null, 2);
  }

  function requestSnapshot() {
    if (state.minimized || document.hidden) return;
    send({ action: 'snapshot', filter: state.tab === 'processes' ? state.filter : '', sort_by: state.sortBy });
  }

  function requestPorts() {
    send({ action: 'ports', listening_only: state.portFilter === 'listen' });
  }

  function resetTimer() {
    clearInterval(state.timer);
    state.timer = null;
    if (state.pollMs > 0) {
      state.timer = setInterval(() => {
        if (state.minimized || document.hidden) return;
        if (state.tab === 'processes') requestSnapshot();
        else if (state.tab === 'ports') requestPorts();
        else requestSnapshot();
      }, state.pollMs);
    }
  }

  function switchTab(tab) {
    state.tab = tab;
    document.querySelectorAll('.tab').forEach(b => b.classList.toggle('active', b.dataset.tab === tab));
    document.querySelectorAll('.view').forEach(v => v.classList.toggle('active', v.id === 'view-' + tab));
    if (tab === 'processes') requestSnapshot();
    if (tab === 'ports') requestPorts();
    if (tab === 'mcp') updateMcpConfig();
  }

  function renderSnapshot(snap, listeningPorts) {
    const cpu = Number(snap.total_cpu_percent || 0);
    const ram = Number(snap.ram_percent || 0);
    $('kpiCpu').textContent = cpu.toFixed(1) + '%';
    $('kpiCores').textContent = `${snap.logical_cores || 1} logical cores`;
    $('kpiRam').textContent = ram.toFixed(1) + '%';
    $('kpiRamSub').textContent = `${fmtBytes(snap.used_ram_bytes)} / ${fmtBytes(snap.total_ram_bytes)}`;
    $('kpiProcs').textContent = String(snap.process_count || 0);
    $('tabProcCount').textContent = String(snap.process_count || 0);
    if (typeof listeningPorts === 'number') {
      $('kpiPorts').textContent = String(listeningPorts);
      $('tabPortCount').textContent = String(listeningPorts);
    }

    const hung = snap.hung_count || 0;
    $('hungBadge').style.display = hung > 0 ? 'inline-flex' : 'none';
    $('hungBadge').textContent = `${hung} FROZEN`;
    $('kpiHungSub').textContent = hung > 0 ? `${hung} app(s) not responding` : 'All GUI apps responsive';
    $('kpiHungSub').style.color = hung > 0 ? 'var(--danger)' : 'var(--text-3)';

    state.cpuHist.push(cpu); if (state.cpuHist.length > 40) state.cpuHist.shift();
    state.ramHist.push(ram); if (state.ramHist.length > 40) state.ramHist.shift();
    renderSpark('sparkCpu', state.cpuHist, '#FAFAFA');
    renderSpark('sparkRam', state.ramHist, '#38BDF8');

    const rows = (snap.processes || []).map(p => {
      const cpuCls = p.cpu_percent >= 25 ? 'high' : (p.cpu_percent >= 8 ? 'med' : '');
      const ramPct = snap.total_ram_bytes > 0 ? Math.min(100, (p.private_bytes / snap.total_ram_bytes) * 100 * 4) : 0;
      const sel = p.pid === state.selectedPid ? ' class="selected"' : '';
      const status = p.is_hung ? '<span class="pill frozen">FROZEN</span>' :
        (p.is_critical ? '<span class="pill muted">SYSTEM</span>' : '<span class="pill ok">OK</span>');
      return `<tr data-pid="${p.pid}"${sel}>
        <td><div class="proc-cell">${iconHtml(p.exe_path)}<div class="proc-meta"><div class="proc-name">${esc(p.name)}</div><div class="proc-path">${esc(maskPath(p.exe_path) || 'Protected / System')}</div></div></div></td>
        <td class="num" style="color:var(--text-2)">${p.pid}</td>
        <td class="num"><div class="bar-cell"><span>${Number(p.cpu_percent).toFixed(1)}%</span><div class="mini-bar"><div class="mini-fill ${cpuCls}" style="width:${Math.min(100, p.cpu_percent)}%"></div></div></div></td>
        <td class="num"><div class="bar-cell"><span>${fmtBytes(p.private_bytes)}</span><div class="mini-bar"><div class="mini-fill ram" style="width:${ramPct.toFixed(0)}%"></div></div></div></td>
        <td class="num" style="color:var(--text-2)">${p.io_bytes_per_sec > 0 ? fmtBytes(p.io_bytes_per_sec) + '/s' : '—'}</td>
        <td>${status}</td>
      </tr>`;
    });
    $('procBody').innerHTML = rows.join('');
  }
)JS";

    static constexpr const char* kScriptJs2 = R"JS(
  function renderPorts() {
    const q = state.filter.trim().toLowerCase();
    const list = state.allPorts.filter(e => {
      if (state.portFilter === 'listen' && e.state !== 'LISTEN' && e.state !== 'UDP') return false;
      if (state.portFilter === 'estab' && e.state !== 'ESTABLISHED') return false;
      if (!q) return true;
      return String(e.local_port).includes(q) || String(e.remote_port).includes(q) ||
        String(e.pid).includes(q) || (e.process_name || '').toLowerCase().includes(q) ||
        (e.local_addr || '').toLowerCase().includes(q);
    });
    if (!list.length) {
      $('portBody').innerHTML = '<tr><td colspan="6" style="text-align:center;color:var(--text-3);padding:28px">No matching ports.</td></tr>';
      return;
    }
    $('portBody').innerHTML = list.slice(0, 300).map(e => {
      const stCls = e.state === 'LISTEN' ? 'ok' : (e.state === 'ESTABLISHED' ? 'estab' : 'muted');
      const rem = e.remote_port ? `${esc(e.remote_addr)}:${e.remote_port}` : '*';
      return `<tr data-pid="${e.pid}">
        <td><span class="pill muted">${esc(e.protocol)}</span></td>
        <td style="font-family:var(--mono)"><span style="color:var(--text-3)">${esc(e.local_addr)}:</span><strong style="color:var(--text)">${e.local_port}</strong></td>
        <td style="font-family:var(--mono);color:var(--text-2)">${rem}</td>
        <td><span class="pill ${stCls}">${esc(e.state)}</span></td>
        <td><div class="proc-cell">${iconHtml(e.exe_path)}<div class="proc-meta"><span class="proc-name">${esc(e.process_name)}</span> <span style="font-family:var(--mono);color:var(--text-3);font-size:11px">#${e.pid}</span></div></div></td>
        <td class="num"><button class="btn sm danger btn-kill" data-kill-pid="${e.pid}" data-orig="Free Port" ${e.is_critical ? 'disabled' : ''}>Free Port</button></td>
      </tr>`;
    }).join('');
  }

  function renderLocks(res) {
    if (!res.ok) {
      $('lockSummary').textContent = '';
      $('lockResults').innerHTML = `<div class="empty-box" style="color:#FF8559">${esc(res.error || 'Scan failed.')}</div>`;
      return;
    }
    const holders = res.holders || [];
    const trunc = res.scan_truncated ? ' (first 128 files)' : '';
    $('lockSummary').textContent = `Scanned ${res.files_scanned} file(s)${trunc} in ${res.target_path} — ${holders.length} locking process(es)`;
    if (!holders.length) {
      $('lockResults').innerHTML = '<div class="empty-box" style="color:var(--emerald)">No active file or module locks detected on this path.</div>';
      return;
    }
    $('lockResults').innerHTML = holders.map(h => `
      <div class="holder-card">
        <div class="proc-cell" style="flex:1">
          ${iconHtml(h.exe_path)}
          <div class="proc-meta">
            <div style="display:flex;align-items:center;gap:8px">
              <span class="proc-name" style="font-size:14px">${esc(h.process_name)}</span>
              <span class="pill muted">PID ${h.pid}</span>
              <span class="pill frozen">${esc(h.app_type)}</span>
            </div>
            <div class="proc-path" style="margin-top:4px">${esc(maskPath(h.exe_path || h.matched_resource))}</div>
          </div>
        </div>
        <div style="display:flex;gap:8px;flex-shrink:0">
          ${h.exe_path ? `<button class="btn sm btn-reveal" data-path="${esc(h.exe_path)}">Reveal</button>` : ''}
          <button class="btn sm danger btn-kill" data-kill-pid="${h.pid}" data-orig="Unlock (End)" ${h.is_critical ? 'disabled' : ''}>Unlock (End)</button>
        </div>
      </div>`).join('');
  }

  function renderDrawer(d) {
    if (!d.found) {
      $('drawer').classList.remove('open');
      showToast('Process exited.', true);
      return;
    }
    $('drawer').classList.add('open');
    $('dName').textContent = d.name;
    $('dPid').textContent = `PID ${d.pid} · PPID ${d.parent_pid} · ${d.threads} threads`;
    const ports = d.ports || [];
    const mods = d.modules || [];
    $('drawerBody').innerHTML = `
      <div class="d-actions">
        ${d.exe_path ? `<button class="btn sm btn-reveal" data-path="${esc(d.exe_path)}">Open Location</button>` : ''}
        <button class="btn sm danger btn-kill" data-kill-pid="${d.pid}" data-orig="End Process" ${d.is_critical ? 'disabled' : ''}>${d.is_critical ? 'System Protected' : 'End Process'}</button>
      </div>
      <div class="d-path">${esc(maskPath(d.exe_path) || 'Protected system binary')}</div>
      <div class="d-grid">
        <div class="d-card"><div class="d-label">Private RAM</div><div class="d-val">${fmtBytes(d.private_bytes)}</div></div>
        <div class="d-card"><div class="d-label">Working Set</div><div class="d-val">${fmtBytes(d.working_set_bytes)}</div></div>
        <div class="d-card"><div class="d-label">Disk Read</div><div class="d-val">${fmtBytes(d.io_read_bytes)}</div></div>
        <div class="d-card"><div class="d-label">Disk Write</div><div class="d-val">${fmtBytes(d.io_write_bytes)}</div></div>
      </div>
      <div>
        <div class="sec-title">Open Ports (${ports.length})</div>
        <div class="mod-list">${ports.length ? ports.map(p => `<div class="mod-item">${esc(p.protocol)} ${esc(p.local_addr)}:${p.local_port} · ${esc(p.state)}</div>`).join('') : '<div class="mod-item" style="color:var(--text-3)">No open sockets</div>'}</div>
      </div>
      <div>
        <div class="sec-title">Loaded DLL Modules (${mods.length}${d.modules_access_denied ? ' — Run as Admin for full list' : ''})</div>
        <div class="mod-list">${mods.length ? mods.map(m => `<div class="mod-item" title="${esc(maskPath(m))}">${esc(maskPath(m))}</div>`).join('') : '<div class="mod-item" style="color:var(--text-3)">Unavailable</div>'}</div>
      </div>`;
  }

  // Event bindings
  document.querySelectorAll('.tab').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab)));
  $('kpiPortsCard').addEventListener('click', () => switchTab('ports'));

  document.querySelectorAll('.cadence button').forEach(b => b.addEventListener('click', () => {
    document.querySelectorAll('.cadence button').forEach(x => x.classList.remove('active'));
    b.classList.add('active');
    state.pollMs = Number(b.dataset.ms);
    resetTimer();
    if (state.pollMs > 0) requestSnapshot();
  }));

  document.querySelectorAll('#view-processes thead th[data-sort]').forEach(th => th.addEventListener('click', () => {
    state.sortBy = th.dataset.sort;
    document.querySelectorAll('#view-processes thead th').forEach(x => x.classList.remove('sorted'));
    th.classList.add('sorted');
    requestSnapshot();
  }));

  document.querySelectorAll('.chip[data-pfilter]').forEach(c => c.addEventListener('click', () => {
    document.querySelectorAll('.chip').forEach(x => x.classList.remove('active'));
    c.classList.add('active');
    state.portFilter = c.dataset.pfilter;
    requestPorts();
  }));

  $('globalSearch').addEventListener('input', (e) => {
    state.filter = e.target.value;
    if (state.tab === 'processes') requestSnapshot();
    else if (state.tab === 'ports') renderPorts();
  });

  window.addEventListener('keydown', (e) => {
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') {
      e.preventDefault(); $('globalSearch').focus(); $('globalSearch').select();
    } else if (e.key === 'Escape') {
      $('drawer').classList.remove('open'); state.selectedPid = null;
    }
  });

  $('btnPickFile').addEventListener('click', () => send({ action: 'pick_file' }));
  $('btnPickFolder').addEventListener('click', () => send({ action: 'pick_folder' }));
  $('btnScanLocks').addEventListener('click', () => {
    const p = $('lockPathInput').value.trim();
    if (!p) return showToast('Enter or pick a file/folder path first.', true);
    send({ action: 'locks', path: p });
  });
  $('lockPathInput').addEventListener('keydown', (e) => { if (e.key === 'Enter') $('btnScanLocks').click(); });
  $('btnRefreshPorts').addEventListener('click', () => requestPorts());
  $('btnCloseDrawer').addEventListener('click', () => { $('drawer').classList.remove('open'); state.selectedPid = null; });
  $('btnPrivacy').addEventListener('click', () => {
    state.privacy = !state.privacy;
    $('btnPrivacy').classList.toggle('primary', state.privacy);
    requestSnapshot();
    showToast(state.privacy ? 'Privacy Mode ON: usernames masked in paths.' : 'Privacy Mode OFF.');
  });

  $('btnCopyMcp').addEventListener('click', () => {
    navigator.clipboard.writeText($('mcpConfigCode').textContent).then(() => showToast('MCP config copied to clipboard.'));
  });
  $('btnCopyCli').addEventListener('click', () => {
    navigator.clipboard.writeText($('cliCheatCode').textContent).then(() => showToast('CLI commands copied.'));
  });

  $('privBadge').addEventListener('click', () => {
    if (!state.isElevated) send({ action: 'elevate' });
  });
  $('btnHideTray').addEventListener('click', () => send({ action: 'hide_to_tray' }));

  function disarmKill() {
    clearTimeout(state.armedTimer);
    state.armedPid = null;
    document.querySelectorAll('.btn-kill.armed').forEach(b => {
      b.classList.remove('armed');
      b.textContent = b.dataset.orig || 'End Process';
    });
  }

  document.body.addEventListener('click', (e) => {
    const killBtn = e.target.closest('[data-kill-pid]');
    if (killBtn) {
      e.stopPropagation();
      const pid = Number(killBtn.dataset.killPid);
      if (killBtn.classList.contains('armed') && state.armedPid === pid) {
        disarmKill();
        send({ action: 'kill', pid });
      } else {
        disarmKill();
        state.armedPid = pid;
        killBtn.classList.add('armed');
        killBtn.textContent = 'Confirm?';
        state.armedTimer = setTimeout(disarmKill, 3500);
      }
      return;
    }
    disarmKill();
    const revBtn = e.target.closest('.btn-reveal');
    if (revBtn) {
      e.stopPropagation();
      send({ action: 'reveal', path: revBtn.dataset.path });
      return;
    }
    const tr = e.target.closest('tr[data-pid]');
    if (tr) {
      state.selectedPid = Number(tr.dataset.pid);
      send({ action: 'inspect', pid: state.selectedPid });
    }
  });

  window.chrome?.webview?.addEventListener('message', (ev) => {
    const msg = ev.data;
    if (!msg || typeof msg !== 'object') return;
    switch (msg.type) {
      case 'init':
        $('verBadge').textContent = 'v' + (msg.version || '1.1.0');
        state.exePath = msg.exe_path || 'procray.exe';
        state.isElevated = !!msg.is_elevated;
        if (msg.privacy_default) {
          state.privacy = true;
          $('btnPrivacy').classList.add('primary');
        }
        $('privBadge').textContent = state.isElevated ? 'ADMIN' : 'Run as Admin ↑';
        $('privBadge').classList.toggle('admin', state.isElevated);
        $('privBadge').classList.toggle('elevate-btn', !state.isElevated);
        $('privBadge').title = state.isElevated ? 'Running with Administrator privileges' : 'Click to restart ProcRay as Administrator';
        updateMcpConfig();
        break;
      case 'snapshot':
        mergeIcons(msg.icons);
        renderSnapshot(msg.data, msg.listening_ports);
        break;
      case 'ports':
        mergeIcons(msg.icons);
        state.allPorts = msg.data?.ports || [];
        renderPorts();
        break;
      case 'picked_path':
        switchTab('locks');
        $('lockPathInput').value = msg.path || '';
        break;
      case 'locks':
        mergeIcons(msg.icons);
        renderLocks(msg.data);
        break;
      case 'inspect':
        renderDrawer(msg.data);
        break;
      case 'kill_result': {
        const r = msg.data || {};
        showToast(r.ok ? `Terminated ${r.process_name || 'PID ' + r.pid}` : (r.message || 'Failed'), !r.ok);
        if (r.ok) {
          if (state.tab === 'locks' && $('lockPathInput').value.trim()) send({ action: 'locks', path: $('lockPathInput').value.trim() });
          if (state.tab === 'ports') requestPorts();
          requestSnapshot();
          if (state.selectedPid === r.pid) $('drawer').classList.remove('open');
        }
        break;
      }
      case 'toast':
        showToast(msg.message || '', !msg.ok);
        break;
      case 'window_state':
        state.minimized = !!msg.minimized;
        if (!state.minimized) requestSnapshot();
        break;
      case 'switch_tab':
        if (msg.tab) switchTab(msg.tab);
        break;
    }
  });

  send({ action: 'init' });
  setTimeout(requestSnapshot, 450);
  setTimeout(requestSnapshot, 1100);
  resetTimer();
})();
</script>
</body>
</html>
)JS";

    std::string html;
    html.reserve(24576);
    html += kHeadCss;
    html += kHeadCss2;
    html += kBodyHtml;
    html += kScriptJs1;
    html += kScriptJs2;
    return html;
}

} // namespace procray
