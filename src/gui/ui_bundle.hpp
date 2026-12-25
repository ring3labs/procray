#pragma once

#include <string>

namespace procray {

inline std::string BuildUiHtml() {
    static constexpr const char* kHeadCss1 = R"CSS(<!doctype html>
<html lang="en" data-theme="dark">
<head>
<meta charset="utf-8">
<title>ProcRay</title>
<style>
:root, :root[data-theme="dark"] {
  color-scheme: dark;
  --bg: #09090B;
  --topbar-bg: #0B0B0E;
  --thead-bg: #0C0C0F;
  --drawer-bg: #0D0D11;
  --surface: #111115;
  --surface-2: #16161C;
  --surface-hover: #1B1B22;
  --row-border: #15151B;
  --row-selected: #1D1D26;
  --border: #1F1F26;
  --border-strong: #2E2E38;
  --border-focus: #4A4A5A;
  --text: #FAFAFA;
  --text-2: #A1A1AA;
  --text-3: #71717A;
  --tab-active-bg: #202028;
  --tab-active-border: #2F2F3B;
  --btn-hover-bg: #23232D;
  --btn-hover-border: #3E3E4E;
  --btn-primary-bg: #FAFAFA;
  --btn-primary-fg: #09090B;
  --btn-primary-hover: #E4E4E7;
  --mini-bar-bg: #1D1D24;
  --ico-fb-bg: #1A1A22;
  --ico-fb-border: #2A2A35;
  --scroll-thumb: #26262F;
  --scroll-thumb-hover: #383846;
  --code-text: #E4E4E7;
  --toast-bg: #1C1C24;
  --toast-shadow: 0 10px 28px rgba(0, 0, 0, 0.48);
  --spark-cpu: #FAFAFA;
  --spark-ram: #38BDF8;
  --spark-gpu: #A855F7;
  --spark-disk: #F59E0B;
  --spark-net: #10B981;
  --violet: #A855F7;
  --violet-soft: rgba(168, 85, 247, 0.14);
  --cyan: #38BDF8;
  --emerald: #10B981;
  --amber: #F59E0B;
  --danger: #FF4D00;
  --danger-text: #FF6B3D;
  --danger-soft: rgba(255, 77, 0, 0.14);
  --cyan-soft: rgba(56, 189, 248, 0.12);
  --emerald-soft: rgba(16, 185, 129, 0.12);
  --amber-soft: rgba(245, 158, 11, 0.14);
  --switch-bg: #262630;
  --switch-border: #363644;
  --switch-knob: #FAFAFA;
  --switch-on-bg: #10B981;
  --mono: 'Cascadia Mono', 'JetBrains Mono', Consolas, monospace;
  --sans: 'Segoe UI', Inter, system-ui, -apple-system, sans-serif;
}
:root[data-theme="light"] {
  color-scheme: light;
  --bg: #F5F6F8;
  --topbar-bg: #FFFFFF;
  --thead-bg: #EFF1F5;
  --drawer-bg: #FFFFFF;
  --surface: #FFFFFF;
  --surface-2: #F1F3F7;
  --surface-hover: #F5F6FA;
  --row-border: #EAECEF;
  --row-selected: #E8EEF9;
  --border: #E2E5EC;
  --border-strong: #CBD0DC;
  --border-focus: #71717A;
  --text: #09090B;
  --text-2: #4B4B57;
  --text-3: #6E7180;
  --tab-active-bg: #FFFFFF;
  --tab-active-border: #CFD4E0;
  --btn-hover-bg: #E7E9F0;
  --btn-hover-border: #BCC2D1;
  --btn-primary-bg: #111115;
  --btn-primary-fg: #FAFAFA;
  --btn-primary-hover: #272730;
  --mini-bar-bg: #E3E6EE;
  --ico-fb-bg: #EFF1F6;
  --ico-fb-border: #D4D8E3;
  --scroll-thumb: #CFD4DF;
  --scroll-thumb-hover: #A6ADBC;
  --code-text: #18181B;
  --toast-bg: #FFFFFF;
  --toast-shadow: 0 10px 28px rgba(15, 23, 42, 0.14);
  --spark-cpu: #18181B;
  --spark-ram: #0284C7;
  --spark-gpu: #7C3AED;
  --spark-disk: #D97706;
  --spark-net: #059669;
  --violet: #7C3AED;
  --violet-soft: rgba(124, 58, 237, 0.11);
  --cyan: #0284C7;
  --emerald: #059669;
  --amber: #D97706;
  --danger: #E03E00;
  --danger-text: #D13600;
  --danger-soft: rgba(224, 62, 0, 0.10);
  --cyan-soft: rgba(2, 132, 199, 0.11);
  --emerald-soft: rgba(5, 150, 105, 0.11);
  --amber-soft: rgba(217, 119, 6, 0.12);
  --switch-bg: #D5D9E3;
  --switch-border: #C3C8D6;
  --switch-knob: #FFFFFF;
  --switch-on-bg: #059669;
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
::-webkit-scrollbar-thumb { background: var(--scroll-thumb); border-radius: 4px; }
::-webkit-scrollbar-thumb:hover { background: var(--scroll-thumb-hover); }

.app { display: flex; flex-direction: column; height: 100vh; }

/* Unified Frameless Titlebar */
.topbar {
  height: 46px; padding: 0 0 0 16px; border-bottom: 1px solid var(--border);
  display: flex; align-items: center; gap: 10px;
  background: var(--topbar-bg);
  app-region: drag; -webkit-app-region: drag;
}
.brand { display: flex; align-items: center; gap: 9px; min-width: 0; transition: opacity .15s ease; }
.drag-spacer { flex: 1; height: 100%; min-width: 14px; }
.brand-name { font-size: 14.5px; font-weight: 600; letter-spacing: -0.02em; }
.brand-org {
  font-family: var(--mono); font-size: 11px; color: var(--text-3);
  border-left: 1px solid var(--border-strong); padding-left: 9px;
}
.badge {
  font-family: var(--mono); font-size: 10.5px; font-weight: 600;
  padding: 2px 7px; border-radius: 5px; letter-spacing: 0.04em;
  border: 1px solid var(--border-strong); color: var(--text-2); background: var(--surface);
  display: inline-flex; align-items: center; gap: 4px;
}
.badge.admin { color: var(--emerald); border-color: rgba(16,185,129,0.35); background: var(--emerald-soft); }
.badge.elevate-btn { cursor: pointer; transition: all .12s; }
.badge.elevate-btn:hover { color: var(--text); border-color: var(--border-focus); background: var(--surface-2); }
.badge.hung { color: var(--danger); border-color: rgba(255,77,0,0.35); background: var(--danger-soft); }
.badge.update-pill {
  cursor: pointer; color: var(--cyan); border-color: rgba(56,189,248,0.4);
  background: var(--cyan-soft); transition: all .12s;
  app-region: no-drag; -webkit-app-region: no-drag;
}
.badge.update-pill:hover { filter: brightness(1.08); }
.proc-cell { display: flex; align-items: center; gap: 10px; min-width: 0; }
.proc-ico { width: 18px; height: 18px; border-radius: 4px; flex-shrink: 0; object-fit: contain; display: block; }
.proc-ico-fb {
  width: 18px; height: 18px; border-radius: 4px; flex-shrink: 0;
  background: var(--ico-fb-bg); border: 1px solid var(--ico-fb-border); display: inline-flex;
  align-items: center; justify-content: center; color: var(--text-3); font-family: var(--mono); font-size: 9px;
}
.proc-meta { min-width: 0; flex: 1; }
.btn.danger.armed { background: var(--danger); color: #FFFFFF; border-color: var(--danger); font-weight: 600; }

.top-controls {
  display: flex; align-items: center; gap: 7px; flex-shrink: 0;
  app-region: no-drag; -webkit-app-region: no-drag;
}
.win-sep {
  width: 1px; height: 18px; background: var(--border); margin: 0 2px 0 6px; flex-shrink: 0;
}
.win-controls {
  display: flex; align-items: stretch; height: 100%; flex-shrink: 0;
  app-region: no-drag; -webkit-app-region: no-drag;
}
.win-btn {
  width: 44px; height: 100%; border: none; background: transparent; color: var(--text-2);
  cursor: pointer; display: inline-flex; align-items: center; justify-content: center;
  transition: background .1s ease, color .1s ease;
  app-region: no-drag; -webkit-app-region: no-drag;
}
.win-btn:hover { background: var(--surface-hover); color: var(--text); }
.win-btn:active { background: var(--btn-hover-bg); }
.win-btn.close { width: 46px; }
.win-btn.close:hover { background: #E81123; color: #FFFFFF; }
.win-btn.close:active { background: #C50F1F; color: #FFFFFF; }
.win-btn svg { width: 10px; height: 10px; display: block; transition: opacity .15s ease; }
body.unfocused .win-btn svg { opacity: 0.45; }
body.unfocused .brand { opacity: 0.72; }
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
.cadence button.active {
  background: var(--tab-active-bg); color: var(--text);
  box-shadow: inset 0 0 0 1px var(--tab-active-border);
}
)CSS";

    static constexpr const char* kHeadCss2 = R"CSS(
/* KPI Strip (Customizable) */
.kpi-strip {
  display: grid; grid-template-columns: repeat(var(--kpi-cols, 4), minmax(0, 1fr)); gap: 10px;
  padding: 12px 20px 8px;
}
.kpi-strip.empty { display: none; }
.kpi {
  background: var(--surface); border: 1px solid var(--border); border-radius: 10px;
  padding: 11px 13px; display: flex; align-items: center; justify-content: space-between;
  gap: 8px; min-height: 74px; min-width: 0; transition: border-color .15s, background .12s;
  cursor: pointer;
}
.kpi.hidden-kpi { display: none; }
.kpi:hover { border-color: var(--border-strong); background: var(--surface-hover); }
.kpi-info { min-width: 0; flex: 1; }
.kpi-label {
  font-family: var(--mono); font-size: 10px; color: var(--text-3);
  text-transform: uppercase; letter-spacing: 0.08em; margin-bottom: 3px;
  white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
}
.kpi-val {
  font-family: var(--mono); font-size: 20px; font-weight: 600;
  font-variant-numeric: tabular-nums; letter-spacing: -0.03em;
  white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
}
.kpi-val-row { display: flex; align-items: baseline; gap: 7px; min-width: 0; }
.kpi-temp {
  font-family: var(--mono); font-size: 11.5px; font-weight: 600;
  padding: 1px 6px; border-radius: 5px; line-height: 1.45;
  font-variant-numeric: tabular-nums; flex-shrink: 0;
  border: 1px solid transparent;
}
.kpi-temp.cool { color: var(--emerald); background: var(--emerald-soft); border-color: rgba(16,185,129,0.28); }
.kpi-temp.warm { color: var(--amber); background: var(--amber-soft); border-color: rgba(245,158,11,0.32); }
.kpi-temp.hot  { color: var(--danger-text); background: var(--danger-soft); border-color: rgba(255,77,0,0.38); }
.kpi-temp.acpi { color: var(--text-2); background: var(--surface-2); border-color: var(--border-strong); }
.kpi-sub {
  font-size: 11px; color: var(--text-3); margin-top: 2px; font-variant-numeric: tabular-nums;
  white-space: nowrap; overflow: hidden; text-overflow: ellipsis;
}
.spark { width: 96px; height: 40px; flex-shrink: 0; }
.kpi-strip.dense { gap: 8px; padding: 10px 20px 6px; }
.kpi-strip.dense .kpi { padding: 9px 11px; min-height: 66px; gap: 6px; }
.kpi-strip.dense .kpi-val { font-size: 18px; }
.kpi-strip.dense .spark { width: 64px; height: 34px; }
@media (max-width: 1080px) {
  .kpi-strip.dense { grid-template-columns: repeat(3, minmax(0, 1fr)); }
}

/* Navigation + Search bar */
.toolbar {
  padding: 6px 20px 12px; display: flex; align-items: center;
  justify-content: space-between; gap: 12px; border-bottom: 1px solid var(--border);
}
.tabs {
  display: inline-flex; gap: 3px; background: var(--surface-2);
  border: 1px solid var(--border); padding: 3px; border-radius: 8px;
}
.tab {
  background: transparent; border: none; color: var(--text-2); cursor: pointer;
  padding: 6px 12px; border-radius: 6px; font-size: 12.5px; font-weight: 500;
  display: inline-flex; align-items: center; gap: 6px; transition: all .12s;
  position: relative;
}
.tab:hover { color: var(--text); }
.tab.active {
  background: var(--tab-active-bg); color: var(--text);
  box-shadow: inset 0 0 0 1px var(--tab-active-border);
}
.tab .count { font-family: var(--mono); font-size: 11px; color: var(--text-3); }
.tab svg { width: 13.5px; height: 13.5px; opacity: 0.85; flex-shrink: 0; }
.tab-dot {
  width: 6px; height: 6px; border-radius: 50%; background: var(--cyan);
  display: none; flex-shrink: 0;
}
.tab-dot.show { display: inline-block; }

.search-wrap { position: relative; width: 290px; min-width: 180px; flex: 0 1 290px; }
.search-input {
  width: 100%; height: 34px; padding: 0 54px 0 12px; border-radius: 8px;
  background: var(--surface); border: 1px solid var(--border); color: var(--text);
  font-size: 12.5px; outline: none; transition: border-color .15s;
}
.search-input:focus { border-color: var(--border-focus); }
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
  position: sticky; top: 0; z-index: 2; background: var(--thead-bg);
  border-bottom: 1px solid var(--border); padding: 9px 14px; text-align: left;
  font-family: var(--mono); font-size: 11px; font-weight: 500; color: var(--text-3);
  text-transform: uppercase; letter-spacing: 0.06em; cursor: pointer;
}
thead th:hover { color: var(--text); }
thead th.sorted { color: var(--text); }
thead th.num, tbody td.num { text-align: right; font-variant-numeric: tabular-nums; font-family: var(--mono); }
tbody tr {
  border-bottom: 1px solid var(--row-border); cursor: pointer; transition: background .08s;
}
tbody tr:hover { background: var(--surface-hover); }
tbody tr.selected { background: var(--row-selected); }
tbody td { padding: 8px 14px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis; vertical-align: middle; }
body.compact tbody td { padding: 4px 12px; font-size: 12.2px; }
body.compact .proc-path { font-size: 10.5px; }
body.compact .proc-ico, body.compact .proc-ico-fb { width: 15px; height: 15px; }
.proc-name { font-weight: 500; color: var(--text); }
.proc-path { font-size: 11px; color: var(--text-3); margin-top: 1px; overflow: hidden; text-overflow: ellipsis; }

.bar-cell { display: inline-flex; align-items: center; gap: 8px; justify-content: flex-end; width: 100%; }
.mini-bar { width: 46px; height: 5px; background: var(--mini-bar-bg); border-radius: 3px; overflow: hidden; flex-shrink: 0; }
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
.pill.warn { color: var(--amber); background: var(--amber-soft); }
.pill.muted { color: var(--text-2); background: var(--surface-2); }

/* Buttons */
.btn {
  display: inline-flex; align-items: center; justify-content: center; gap: 6px;
  height: 32px; padding: 0 12px; border-radius: 7px; font-size: 12.5px; font-weight: 500;
  border: 1px solid var(--border-strong); background: var(--surface-2); color: var(--text);
  cursor: pointer; transition: all .12s; white-space: nowrap;
}
.btn:hover { background: var(--btn-hover-bg); border-color: var(--btn-hover-border); }
.btn.primary { background: var(--btn-primary-bg); color: var(--btn-primary-fg); border-color: var(--btn-primary-bg); font-weight: 600; }
.btn.primary:hover { background: var(--btn-primary-hover); border-color: var(--btn-primary-hover); }
.btn.danger { color: var(--danger-text); border-color: rgba(255,77,0,0.35); background: rgba(255,77,0,0.08); }
.btn.danger:hover { background: rgba(255,77,0,0.18); }
.btn.sm { height: 26px; padding: 0 9px; font-size: 11.5px; }
.btn:disabled { opacity: 0.4; cursor: not-allowed; }
)CSS";

    static constexpr const char* kHeadCss3 = R"CSS(
/* Drawer (Process Deep X-Ray) */
.drawer {
  width: 390px; border-left: 1px solid var(--border); background: var(--drawer-bg);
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
.text-input:focus { border-color: var(--border-focus); }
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
  gap: 12px; background: var(--thead-bg); border-bottom: 1px solid var(--border);
}
.chips { display: flex; gap: 6px; }
.chip {
  background: var(--surface); border: 1px solid var(--border); color: var(--text-2);
  padding: 4px 11px; border-radius: 6px; font-size: 12px; cursor: pointer; transition: all .12s;
}
.chip:hover { color: var(--text); border-color: var(--border-strong); }
.chip.active { background: var(--tab-active-bg); color: var(--text); border-color: var(--tab-active-border); }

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
  padding: 14px; font-family: var(--mono); font-size: 11.8px; color: var(--code-text);
  overflow-x: auto; user-select: text; line-height: 1.55; margin: 0;
}
.tool-item {
  background: var(--surface); border: 1px solid var(--border); border-radius: 8px;
  padding: 10px 12px;
}
.tool-name { font-family: var(--mono); font-size: 12px; color: var(--cyan); font-weight: 600; }
.tool-desc { font-size: 12px; color: var(--text-2); margin-top: 3px; }

/* Settings Page */
.settings-shell { flex: 1; display: flex; overflow: hidden; }
.settings-nav {
  width: 220px; flex-shrink: 0; border-right: 1px solid var(--border);
  background: var(--thead-bg); padding: 16px 12px; display: flex; flex-direction: column; gap: 3px;
  overflow-y: auto;
}
.settings-nav-hdr {
  font-family: var(--mono); font-size: 10px; color: var(--text-3);
  text-transform: uppercase; letter-spacing: 0.08em; padding: 4px 10px 8px;
}
.snav-item {
  background: transparent; border: 1px solid transparent; color: var(--text-2);
  text-align: left; padding: 8px 10px; border-radius: 7px; font-size: 12.5px; font-weight: 500;
  cursor: pointer; display: flex; align-items: center; justify-content: space-between; gap: 8px;
  transition: all .12s;
}
.snav-item:hover { background: var(--surface-hover); color: var(--text); }
.snav-item.active {
  background: var(--tab-active-bg); color: var(--text);
  border-color: var(--tab-active-border);
}
.snav-left { display: inline-flex; align-items: center; gap: 8px; min-width: 0; }
.snav-item svg { width: 14px; height: 14px; opacity: 0.8; flex-shrink: 0; }
.settings-content {
  flex: 1; overflow-y: auto; padding: 20px 28px 36px;
}
.settings-inner { max-width: 780px; margin: 0 auto; display: flex; flex-direction: column; gap: 22px; }
.s-section { display: flex; flex-direction: column; gap: 8px; scroll-margin-top: 16px; }
.s-section.hidden-by-filter { display: none; }
.s-sec-hdr { display: flex; align-items: baseline; justify-content: space-between; padding: 0 2px; }
.s-sec-title { font-size: 14px; font-weight: 600; color: var(--text); letter-spacing: -0.01em; }
.s-sec-sub { font-size: 11.5px; color: var(--text-3); }
.s-card {
  background: var(--surface); border: 1px solid var(--border); border-radius: 11px;
  overflow: hidden;
}
.s-row {
  padding: 13px 16px; display: flex; align-items: center; justify-content: space-between;
  gap: 18px; border-bottom: 1px solid var(--row-border); transition: background .1s;
}
.s-row:last-child { border-bottom: none; }
.s-row:hover { background: var(--surface-hover); }
.s-row.hidden-by-filter { display: none; }
.s-info { min-width: 0; flex: 1; }
.s-label { font-size: 13px; font-weight: 500; color: var(--text); display: flex; align-items: center; gap: 7px; flex-wrap: wrap; }
.s-desc { font-size: 11.8px; color: var(--text-3); margin-top: 2px; line-height: 1.4; }
.s-ctrl { flex-shrink: 0; display: flex; align-items: center; gap: 8px; }

/* Toggle Switch */
.switch { position: relative; display: inline-block; width: 38px; height: 21px; cursor: pointer; }
.switch input { opacity: 0; width: 0; height: 0; position: absolute; }
.switch-track {
  position: absolute; inset: 0; border-radius: 999px;
  background: var(--switch-bg); border: 1px solid var(--switch-border);
  transition: background .16s ease, border-color .16s ease;
}
.switch-track::after {
  content: ''; position: absolute; left: 2px; top: 2px; width: 15px; height: 15px;
  border-radius: 50%; background: var(--switch-knob);
  box-shadow: 0 1px 3px rgba(0, 0, 0, 0.3);
  transition: transform .16s ease;
}
.switch input:checked + .switch-track {
  background: var(--switch-on-bg); border-color: var(--switch-on-bg);
}
.switch input:checked + .switch-track::after { transform: translateX(17px); }
.switch input:focus-visible + .switch-track { outline: 2px solid var(--cyan); outline-offset: 2px; }

/* Segmented Control & Select */
.seg {
  display: inline-flex; background: var(--surface-2); border: 1px solid var(--border);
  border-radius: 8px; padding: 2px; gap: 2px;
}
.seg button {
  background: transparent; border: none; color: var(--text-2); cursor: pointer;
  padding: 5px 11px; border-radius: 6px; font-size: 12px; font-weight: 500;
  transition: all .12s; white-space: nowrap;
}
.seg button:hover { color: var(--text); }
.seg button.active {
  background: var(--tab-active-bg); color: var(--text);
  box-shadow: inset 0 0 0 1px var(--tab-active-border);
}
.s-select {
  height: 31px; min-width: 175px; padding: 0 10px; border-radius: 7px;
  background: var(--surface-2); border: 1px solid var(--border-strong); color: var(--text);
  font-family: var(--sans); font-size: 12.2px; outline: none; cursor: pointer;
}
.s-select:focus { border-color: var(--border-focus); }

/* Update Card */
.upd-banner {
  padding: 15px 16px; display: flex; flex-direction: column; gap: 11px;
  border-bottom: 1px solid var(--row-border);
}
.upd-top { display: flex; align-items: center; justify-content: space-between; gap: 12px; flex-wrap: wrap; }
.upd-meta { display: flex; align-items: center; gap: 9px; flex-wrap: wrap; }
.upd-ver { font-family: var(--mono); font-size: 13.5px; font-weight: 600; }
.upd-actions { display: flex; align-items: center; gap: 7px; flex-wrap: wrap; }
.upd-prog-wrap {
  display: none; flex-direction: column; gap: 5px;
}
.upd-prog-wrap.show { display: flex; }
.upd-bar { height: 6px; width: 100%; background: var(--mini-bar-bg); border-radius: 4px; overflow: hidden; }
.upd-fill { height: 100%; width: 0%; background: var(--cyan); border-radius: 4px; transition: width .15s linear; }
.upd-prog-text { font-family: var(--mono); font-size: 11px; color: var(--text-3); display: flex; justify-content: space-between; }
.upd-notes {
  display: none; background: var(--bg); border: 1px solid var(--border); border-radius: 8px;
  padding: 10px 12px; font-family: var(--mono); font-size: 11.2px; color: var(--text-2);
  white-space: pre-wrap; max-height: 140px; overflow-y: auto; user-select: text; line-height: 1.5;
}
.upd-notes.show { display: block; }
.upd-hash {
  font-family: var(--mono); font-size: 10.8px; color: var(--emerald);
  word-break: break-all; user-select: text;
}
.about-box {
  padding: 15px 16px; display: flex; align-items: center; justify-content: space-between; gap: 14px; flex-wrap: wrap;
}
.about-left { display: flex; align-items: center; gap: 12px; }
.about-title { font-size: 14px; font-weight: 600; }
.about-sub { font-family: var(--mono); font-size: 11px; color: var(--text-3); margin-top: 2px; }
.s-path-chip {
  font-family: var(--mono); font-size: 11px; color: var(--text-2);
  background: var(--bg); border: 1px solid var(--border); padding: 3px 8px;
  border-radius: 6px; max-width: 440px; overflow: hidden; text-overflow: ellipsis;
  white-space: nowrap; user-select: text; display: inline-block; margin-top: 4px;
}

.toast {
  position: fixed; bottom: 18px; right: 20px; z-index: 99;
  background: var(--toast-bg); border: 1px solid var(--border-strong); color: var(--text);
  padding: 9px 14px; border-radius: 8px; font-size: 12.5px; box-shadow: var(--toast-shadow);
  opacity: 0; transform: translateY(8px); pointer-events: none; transition: all .18s;
  app-region: no-drag; -webkit-app-region: no-drag;
}
.toast.show { opacity: 1; transform: translateY(0); }
.toast.err { border-color: rgba(255,77,0,0.5); color: var(--danger-text); }
)CSS";

    static constexpr const char* kHeadCss4 = R"CSS(
/* Hardware Tab & Widget Grid */
.pill.violet { color: var(--violet); background: var(--violet-soft); }
.hw-top {
  display: flex; align-items: center; justify-content: space-between; gap: 12px; flex-wrap: wrap;
}
.hw-title { font-size: 15px; font-weight: 600; letter-spacing: -0.015em; }
.hw-subtitle { font-family: var(--mono); font-size: 11px; color: var(--text-3); margin-top: 2px; }
.hw-sec { display: flex; flex-direction: column; gap: 9px; }
.hw-sec-hdr { display: flex; align-items: center; justify-content: space-between; }
.hw-grid-2 { display: grid; grid-template-columns: repeat(2, minmax(0, 1fr)); gap: 12px; }
.hw-grid-disks { display: grid; grid-template-columns: repeat(auto-fill, minmax(330px, 1fr)); gap: 12px; }
@media (max-width: 960px) { .hw-grid-2 { grid-template-columns: 1fr; } }
.hw-card {
  background: var(--surface); border: 1px solid var(--border); border-radius: 11px;
  padding: 14px 16px; display: flex; flex-direction: column; gap: 11px;
  transition: border-color .15s;
}
.hw-card:hover { border-color: var(--border-strong); }
.hw-card-hdr { display: flex; align-items: flex-start; justify-content: space-between; gap: 12px; }
.hw-card-name { font-size: 13.5px; font-weight: 600; color: var(--text); word-break: break-word; }
.hw-card-meta { font-family: var(--mono); font-size: 11px; color: var(--text-3); margin-top: 2px; }
.hw-big { font-family: var(--mono); font-size: 20px; font-weight: 600; font-variant-numeric: tabular-nums; flex-shrink: 0; }
.hw-badges { display: flex; align-items: center; gap: 6px; flex-wrap: wrap; margin-bottom: 4px; }
.hw-bar-wrap { display: flex; flex-direction: column; gap: 4px; }
.hw-bar-lbl {
  display: flex; justify-content: space-between; font-family: var(--mono);
  font-size: 11px; color: var(--text-2); font-variant-numeric: tabular-nums;
}
.hw-bar { height: 6px; width: 100%; background: var(--mini-bar-bg); border-radius: 4px; overflow: hidden; }
.hw-fill { height: 100%; border-radius: 4px; transition: width .25s ease; background: var(--text); }
.hw-fill.ram { background: var(--cyan); }
.hw-fill.gpu { background: var(--violet); }
.hw-fill.disk { background: var(--amber); }
.hw-fill.net { background: var(--emerald); }
.hw-fill.high { background: var(--danger); }
.hw-stats { display: grid; grid-template-columns: repeat(auto-fit, minmax(108px, 1fr)); gap: 7px; }
.hw-stat {
  background: var(--bg); border: 1px solid var(--border); border-radius: 7px; padding: 7px 9px;
}
.hw-stat-k { font-family: var(--mono); font-size: 9.8px; color: var(--text-3); text-transform: uppercase; letter-spacing: 0.05em; }
.hw-stat-v { font-family: var(--mono); font-size: 12.2px; font-weight: 600; margin-top: 2px; font-variant-numeric: tabular-nums; }
.hw-vols { display: flex; gap: 6px; flex-wrap: wrap; }
.hw-vol-chip {
  font-family: var(--mono); font-size: 10.8px; color: var(--text-2);
  background: var(--surface-2); border: 1px solid var(--border); border-radius: 6px;
  padding: 3px 8px;
}
.hw-spark-row { display: flex; align-items: center; justify-content: space-between; gap: 12px; }
.hw-spark { width: 130px; height: 42px; flex-shrink: 0; }
.widget-grid {
  display: grid; grid-template-columns: repeat(2, minmax(0, 1fr));
}
.widget-item {
  padding: 11px 16px; display: flex; align-items: center; justify-content: space-between; gap: 12px;
  border-bottom: 1px solid var(--row-border); border-right: 1px solid var(--row-border);
  transition: background .1s;
}
.widget-item:nth-child(2n) { border-right: none; }
.widget-item:last-child:nth-child(odd) { grid-column: 1 / -1; border-right: none; }
.widget-item:hover { background: var(--surface-hover); }
.widget-item-name { font-size: 12.5px; font-weight: 500; color: var(--text); }
.widget-item-sub { font-size: 11px; color: var(--text-3); margin-top: 1px; }

/* Persistent Update Notification Card */
.upd-notice {
  position: fixed; bottom: 18px; right: 20px; z-index: 95;
  width: 356px; max-width: calc(100vw - 36px);
  background: var(--toast-bg); border: 1px solid rgba(56,189,248,0.42);
  border-radius: 12px; padding: 13px 14px;
  box-shadow: var(--toast-shadow), 0 0 0 1px rgba(56,189,248,0.08);
  display: none; flex-direction: column; gap: 9px;
  app-region: no-drag; -webkit-app-region: no-drag;
}
.upd-notice.show { display: flex; animation: updSlideIn .2s ease-out; }
.upd-notice.ready { border-color: rgba(16,185,129,0.48); box-shadow: var(--toast-shadow), 0 0 0 1px rgba(16,185,129,0.1); }
@keyframes updSlideIn { from { opacity: 0; transform: translateY(10px); } to { opacity: 1; transform: translateY(0); } }
.upd-notice-hdr { display: flex; align-items: flex-start; justify-content: space-between; gap: 10px; }
.upd-notice-title-wrap { display: flex; align-items: center; gap: 8px; min-width: 0; }
.upd-notice-dot { width: 8px; height: 8px; border-radius: 50%; background: var(--cyan); flex-shrink: 0; }
.upd-notice.ready .upd-notice-dot { background: var(--emerald); }
.upd-notice-title { font-size: 13px; font-weight: 600; color: var(--text); }
.upd-notice-x {
  background: transparent; border: none; color: var(--text-3); cursor: pointer;
  width: 22px; height: 22px; border-radius: 5px; display: inline-flex;
  align-items: center; justify-content: center; flex-shrink: 0; font-size: 13px;
}
.upd-notice-x:hover { background: var(--surface-hover); color: var(--text); }
.upd-notice-meta { font-family: var(--mono); font-size: 11px; color: var(--text-2); line-height: 1.4; }
.upd-notice-snippet {
  font-size: 11.6px; color: var(--text-3); line-height: 1.45; white-space: pre-line;
  display: -webkit-box; -webkit-line-clamp: 3; -webkit-box-orient: vertical; overflow: hidden;
}
.upd-notice-actions { display: flex; align-items: center; gap: 7px; flex-wrap: wrap; }
.upd-notes-bar {
  display: none; align-items: center; justify-content: space-between; gap: 8px;
  font-family: var(--mono); font-size: 10.5px; color: var(--text-3); margin-bottom: -4px;
}
.upd-notes-bar.show { display: flex; }
.upd-link-btn {
  background: transparent; border: none; color: var(--cyan); cursor: pointer;
  font-family: var(--mono); font-size: 10.5px; padding: 0;
}
.upd-link-btn:hover { text-decoration: underline; }
</style>
</head>
)CSS";

    static constexpr const char* kBodyHtml1 = R"HTML(<body>
<div class="app">
  <header class="topbar" id="topbar">
    <div class="brand">
      <svg width="22" height="22" viewBox="0 0 1024 1024" aria-hidden="true">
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
      <span class="badge" id="verBadge">v1.5.0</span>
      <button type="button" class="badge update-pill" id="updateBadge" style="display:none"></button>
      <span class="brand-org">ring3labs</span>
    </div>
    <div class="drag-spacer" aria-hidden="true"></div>
    <div class="top-controls">
      <button type="button" class="badge elevate-btn" id="privBadge" data-i18n="run_as_admin">Run as Admin ↑</button>
      <span class="badge hung" id="hungBadge" style="display:none">0 FROZEN</span>
      <button class="btn sm" id="btnPrivacy" data-i18n="privacy_btn">Privacy</button>
      <div class="cadence" id="topCadence">
        <button data-ms="1000">1s</button>
        <button data-ms="2000" class="active">2s</button>
        <button data-ms="5000">5s</button>
        <button data-ms="0" data-i18n="pause">Pause</button>
      </div>
    </div>
    <div class="win-sep" aria-hidden="true"></div>
    <div class="win-controls">
      <button type="button" class="win-btn" id="btnWinMin" aria-label="Minimize">
        <svg viewBox="0 0 10 10"><path d="M1 5.5h8" stroke="currentColor" stroke-width="1.1" fill="none"/></svg>
      </button>
      <button type="button" class="win-btn" id="btnWinMax" aria-label="Maximize">
        <svg id="icoWinMax" viewBox="0 0 10 10"><rect x="1.5" y="1.5" width="7" height="7" rx="1" stroke="currentColor" stroke-width="1.1" fill="none"/></svg>
      </button>
      <button type="button" class="win-btn close" id="btnWinClose" aria-label="Close">
        <svg viewBox="0 0 10 10"><path d="M1.7 1.7l6.6 6.6M8.3 1.7l-6.6 6.6" stroke="currentColor" stroke-width="1.15" stroke-linecap="round" fill="none"/></svg>
      </button>
    </div>
  </header>

  <section class="kpi-strip" id="kpiStrip">
    <div class="kpi" data-kpi="cpu" id="kpiCpuCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_cpu">CPU Load</div>
        <div class="kpi-val-row">
          <div class="kpi-val" id="kpiCpu">--%</div>
          <span class="kpi-temp" id="kpiCpuTemp" style="display:none">--°C</span>
        </div>
        <div class="kpi-sub" id="kpiCores">--</div>
      </div>
      <svg class="spark" id="sparkCpu" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi hidden-kpi" data-kpi="cpu_temp" id="kpiCpuTempCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_cpu_temp">CPU Temp</div>
        <div class="kpi-val" id="kpiCpuTempVal">--°C</div>
        <div class="kpi-sub" id="kpiCpuTempSub">--</div>
      </div>
      <svg class="spark" id="sparkCpuTemp" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi" data-kpi="ram" id="kpiRamCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_ram">Physical RAM</div>
        <div class="kpi-val" id="kpiRam">--%</div>
        <div class="kpi-sub" id="kpiRamSub">-- / -- GB</div>
      </div>
      <svg class="spark" id="sparkRam" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi" data-kpi="gpu" id="kpiGpuCard">
      <div class="kpi-info">
        <div class="kpi-label" id="kpiGpuLbl" data-i18n="kpi_gpu">GPU</div>
        <div class="kpi-val-row">
          <div class="kpi-val" id="kpiGpu">--%</div>
          <span class="kpi-temp" id="kpiGpuTemp" style="display:none">--°C</span>
        </div>
        <div class="kpi-sub" id="kpiGpuSub">--</div>
      </div>
      <svg class="spark" id="sparkGpu" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi hidden-kpi" data-kpi="gpu_temp" id="kpiGpuTempCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_gpu_temp">GPU Temp</div>
        <div class="kpi-val" id="kpiGpuTempVal">--°C</div>
        <div class="kpi-sub" id="kpiGpuTempSub">--</div>
      </div>
      <svg class="spark" id="sparkGpuTemp" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi" data-kpi="disk" id="kpiDiskCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_disk">Disks (SSD / HDD)</div>
        <div class="kpi-val-row">
          <div class="kpi-val" id="kpiDisk">--%</div>
          <span class="kpi-temp" id="kpiDiskTemp" style="display:none">--°C</span>
        </div>
        <div class="kpi-sub" id="kpiDiskSub">--</div>
      </div>
      <svg class="spark" id="sparkDisk" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi hidden-kpi" data-kpi="disk_temp" id="kpiDiskTempCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_disk_temp">Disk Temp</div>
        <div class="kpi-val" id="kpiDiskTempVal">--°C</div>
        <div class="kpi-sub" id="kpiDiskTempSub">--</div>
      </div>
      <svg class="spark" id="sparkDiskTemp" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi hidden-kpi" data-kpi="net" id="kpiNetCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_net">Network</div>
        <div class="kpi-val" id="kpiNet">--</div>
        <div class="kpi-sub" id="kpiNetSub">--</div>
      </div>
      <svg class="spark" id="sparkNet" viewBox="0 0 108 42"></svg>
    </div>
    <div class="kpi" data-kpi="procs" id="kpiProcsCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_procs">Processes</div>
        <div class="kpi-val" id="kpiProcs">--</div>
        <div class="kpi-sub" id="kpiHungSub">All GUI apps responsive</div>
      </div>
    </div>
    <div class="kpi" data-kpi="ports" id="kpiPortsCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_ports">Listening Ports</div>
        <div class="kpi-val" id="kpiPorts">--</div>
        <div class="kpi-sub" data-i18n="kpi_ports_sub">Click to open Port Radar →</div>
      </div>
    </div>
    <div class="kpi hidden-kpi" data-kpi="battery" id="kpiBatteryCard">
      <div class="kpi-info">
        <div class="kpi-label" data-i18n="kpi_battery">Power &amp; Uptime</div>
        <div class="kpi-val" id="kpiBattery">--</div>
        <div class="kpi-sub" id="kpiBatterySub">--</div>
      </div>
    </div>
  </section>

  <nav class="toolbar">
    <div class="tabs">
      <button class="tab active" data-tab="processes"><span data-i18n="tab_processes">Processes</span> <span class="count" id="tabProcCount"></span></button>
      <button class="tab" data-tab="hardware"><span data-i18n="tab_hardware">Hardware</span> <span class="count" id="tabHwCount"></span></button>
      <button class="tab" data-tab="locks"><span data-i18n="tab_locks">File Unlocker</span></button>
      <button class="tab" data-tab="ports"><span data-i18n="tab_ports">Port Radar</span> <span class="count" id="tabPortCount"></span></button>
      <button class="tab" data-tab="mcp"><span data-i18n="tab_mcp">AI / MCP</span></button>
      <button class="tab" data-tab="settings" title="Ctrl+,">
        <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-hidden="true">
          <circle cx="12" cy="12" r="3"/><path d="M19.4 15a1.65 1.65 0 0 0 .33 1.82l.06.06a2 2 0 1 1-2.83 2.83l-.06-.06a1.65 1.65 0 0 0-1.82-.33 1.65 1.65 0 0 0-1 1.51V21a2 2 0 1 1-4 0v-.09A1.65 1.65 0 0 0 9 19.4a1.65 1.65 0 0 0-1.82.33l-.06.06a2 2 0 1 1-2.83-2.83l.06-.06a1.65 1.65 0 0 0 .33-1.82 1.65 1.65 0 0 0-1.51-1H3a2 2 0 1 1 0-4h.09A1.65 1.65 0 0 0 4.6 9a1.65 1.65 0 0 0-.33-1.82l-.06-.06a2 2 0 1 1 2.83-2.83l.06.06a1.65 1.65 0 0 0 1.82.33H9a1.65 1.65 0 0 0 1-1.51V3a2 2 0 1 1 4 0v.09a1.65 1.65 0 0 0 1 1.51 1.65 1.65 0 0 0 1.82-.33l.06-.06a2 2 0 1 1 2.83 2.83l-.06.06a1.65 1.65 0 0 0-.33 1.82V9c.26.6.85 1 1.51 1H21a2 2 0 1 1 0 4h-.09a1.65 1.65 0 0 0-1.51 1z"/>
        </svg>
        <span data-i18n="tab_settings">Settings</span>
        <span class="tab-dot" id="settingsTabDot"></span>
      </button>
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
              <th style="width:36%" data-sort="name" data-i18n="col_process">Process</th>
              <th style="width:9%" class="num" data-sort="pid" data-i18n="col_pid">PID</th>
              <th style="width:15%" class="num sorted" data-sort="cpu" data-i18n="col_cpu">CPU %</th>
              <th style="width:17%" class="num" data-sort="ram" data-i18n="col_ram">Private RAM</th>
              <th style="width:11%" class="num" data-sort="io" data-i18n="col_io">Disk I/O</th>
              <th style="width:12%" data-i18n="col_status">Status</th>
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
          <div>
            <div style="font-size:14px;font-weight:600" data-i18n="lock_title">Who holds a lock on this file or folder?</div>
            <div style="font-size:12px;color:var(--text-3);margin-top:2px" data-i18n="lock_desc">Uses Windows Restart Manager + loaded module prefix scan. Drop any file/folder onto the window or pick below.</div>
          </div>
          <div class="lock-row">
            <input class="text-input" id="lockPathInput" placeholder="e.g. D:\project\build or C:\temp\locked.db">
            <button class="btn" id="btnPickFile" data-i18n="pick_file">Pick File</button>
            <button class="btn" id="btnPickFolder" data-i18n="pick_folder">Pick Folder</button>
            <button class="btn primary" id="btnScanLocks" data-i18n="scan_locks">Scan Locks</button>
          </div>
        </div>
        <div id="lockSummary" style="font-family:var(--mono);font-size:11.5px;color:var(--text-3)"></div>
        <div id="lockResults" style="display:flex;flex-direction:column;gap:8px">
          <div class="empty-box" data-i18n="lock_empty">Choose or drop a file or build folder to find every process holding it open.</div>
        </div>
      </div>
    </section>

    <!-- TAB 3: PORT RADAR -->
    <section class="view" id="view-ports">
      <div class="subbar">
        <div class="chips">
          <button class="chip active" data-pfilter="listen" data-i18n="ports_listen">Listening</button>
          <button class="chip" data-pfilter="estab" data-i18n="ports_estab">Established</button>
          <button class="chip" data-pfilter="all" data-i18n="ports_all">All Sockets</button>
        </div>
        <button class="btn sm" id="btnRefreshPorts" data-i18n="refresh_ports">Refresh Ports</button>
      </div>
      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th style="width:9%" data-i18n="col_proto">Proto</th>
              <th style="width:23%" data-i18n="col_local">Local Endpoint</th>
              <th style="width:21%" data-i18n="col_remote">Remote</th>
              <th style="width:13%" data-i18n="col_state">State</th>
              <th style="width:22%" data-i18n="col_proc_pid">Process / PID</th>
              <th style="width:12%" class="num" data-i18n="col_action">Action</th>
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
                <span data-i18n="mcp_cfg_title">MCP SERVER CONFIG (Claude Code · Cursor · Antigravity)</span>
                <button class="btn sm primary" id="btnCopyMcp" data-i18n="copy_json">Copy JSON</button>
              </div>
              <pre class="code" id="mcpConfigCode"></pre>
            </div>
            <div class="code-card">
              <div class="code-hdr">
                <span data-i18n="cli_title">CLI CHEAT-SHEET</span>
                <button class="btn sm" id="btnCopyCli" data-i18n="copy">Copy</button>
              </div>
              <pre class="code" id="cliCheatCode">procray ps --top 15 --sort ram
procray hw --json
procray port 3000 --json
procray lock "D:\my-app\build" --json
procray inspect 1234 --json
procray update --check --json
procray --mcp</pre>
            </div>
          </div>
          <div style="display:flex;flex-direction:column;gap:8px">
            <div class="sec-title" data-i18n="mcp_tools_hdr">7 Built-In MCP Tools (Zero External Deps)</div>
            <div class="tool-item"><div class="tool-name">get_system_overview</div><div class="tool-desc" data-i18n="mcp_t1">Live CPU %, RAM usage, hung GUI alerts, and top 10 consumers.</div></div>
            <div class="tool-item"><div class="tool-name">get_hardware_telemetry</div><div class="tool-desc" data-i18n="mcp_t7">Live GPUs (load, VRAM, temp/power), SSD/NVMe/HDD drives, network &amp; power.</div></div>
            <div class="tool-item"><div class="tool-name">list_processes</div><div class="tool-desc" data-i18n="mcp_t2">Filter and sort processes by CPU, private RAM, or Disk I/O.</div></div>
            <div class="tool-item"><div class="tool-name">find_port_owner</div><div class="tool-desc" data-i18n="mcp_t3">Resolve which PID owns any TCP/UDP port (IPv4 &amp; IPv6).</div></div>
            <div class="tool-item"><div class="tool-name">find_file_locks</div><div class="tool-desc" data-i18n="mcp_t4">Restart Manager + module scan for locked files or build folders.</div></div>
            <div class="tool-item"><div class="tool-name">inspect_process</div><div class="tool-desc" data-i18n="mcp_t5">Deep X-ray of a PID: full path, memory, I/O, open ports, DLLs.</div></div>
            <div class="tool-item"><div class="tool-name">kill_process</div><div class="tool-desc" data-i18n="mcp_t6">Guarded termination (critical Windows system PIDs are blocked).</div></div>
          </div>
        </div>
      </div>
    </section>
    <!-- TAB 5: HARDWARE -->
)HTML";

    static constexpr const char* kBodyHtmlHw = R"HTML(
    <section class="view" id="view-hardware">
      <div class="panel-pad" id="hwPanel">
        <div class="hw-top">
          <div>
            <div class="hw-title" data-i18n="hw_title">Hardware Telemetry</div>
            <div class="hw-subtitle" id="hwSummaryLine">--</div>
          </div>
          <button class="btn sm" id="btnCustomizeWidgets" data-i18n="hw_customize_btn">Customize Widgets ⚙</button>
        </div>
        <div id="hwContent" style="display:flex;flex-direction:column;gap:16px"></div>
      </div>
    </section>
)HTML";

    static constexpr const char* kBodyHtml2 = R"HTML(
    <!-- TAB 6: SETTINGS -->
    <section class="view" id="view-settings">
      <div class="settings-shell">
        <aside class="settings-nav" id="settingsNav">
          <div class="settings-nav-hdr" data-i18n="s_nav_title">Preferences</div>
          <button class="snav-item active" data-sec="sec-general">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="18" height="18" rx="3"/><path d="M3 9h18"/></svg>
              <span data-i18n="s_nav_general">General &amp; Startup</span>
            </span>
          </button>
          <button class="snav-item" data-sec="sec-appearance">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="5"/><path d="M12 1v2M12 21v2M4.22 4.22l1.42 1.42M18.36 18.36l1.42 1.42M1 12h2M21 12h2M4.22 19.78l1.42-1.42M18.36 5.64l1.42-1.42"/></svg>
              <span data-i18n="s_nav_appearance">Appearance &amp; Language</span>
            </span>
          </button>
          <button class="snav-item" data-sec="sec-widgets">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><rect x="3" y="3" width="7" height="7" rx="1"/><rect x="14" y="3" width="7" height="7" rx="1"/><rect x="3" y="14" width="7" height="7" rx="1"/><rect x="14" y="14" width="7" height="7" rx="1"/></svg>
              <span data-i18n="s_nav_widgets">Hardware &amp; Widgets</span>
            </span>
          </button>
          <button class="snav-item" data-sec="sec-monitoring">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><polyline points="22 12 18 12 15 21 9 3 6 12 2 12"/></svg>
              <span data-i18n="s_nav_monitoring">Monitoring</span>
            </span>
          </button>
          <button class="snav-item" data-sec="sec-safety">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M12 22s8-4 8-10V5l-8-3-8 3v7c0 6 8 10 8 10z"/></svg>
              <span data-i18n="s_nav_safety">Safety &amp; Privacy</span>
            </span>
          </button>
          <button class="snav-item" data-sec="sec-updates">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><path d="M21 15v4a2 2 0 0 1-2 2H5a2 2 0 0 1-2-2v-4"/><polyline points="7 10 12 15 17 10"/><line x1="12" y1="15" x2="12" y2="3"/></svg>
              <span data-i18n="s_nav_updates">Updates</span>
            </span>
            <span class="tab-dot" id="snavUpdateDot"></span>
          </button>
          <button class="snav-item" data-sec="sec-about">
            <span class="snav-left">
              <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2"><circle cx="12" cy="12" r="10"/><line x1="12" y1="16" x2="12" y2="12"/><line x1="12" y1="8" x2="12.01" y2="8"/></svg>
              <span data-i18n="s_nav_about">Data &amp; About</span>
            </span>
          </button>
        </aside>

        <div class="settings-content" id="settingsScroll">
          <div class="settings-inner">

            <!-- 1. GENERAL & STARTUP -->
            <div class="s-section" id="sec-general">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_general">General &amp; Startup</span>
                <span class="s-sec-sub" data-i18n="s_general_sub">Startup, system tray &amp; window behavior</span>
              </div>
              <div class="s-card">
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label">
                      <span data-i18n="s_autostart">Launch ProcRay at Windows startup</span>
                      <span class="pill warn" id="autostartWarnBadge" style="display:none" data-i18n="s_autostart_blocked">Disabled in Task Manager</span>
                    </div>
                    <div class="s-desc" data-i18n="s_autostart_desc">Registers ProcRay in current user Run key (HKCU) with no background service.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="autostart"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_start_min">Start minimized to system tray</div>
                    <div class="s-desc" data-i18n="s_start_min_desc">Starts silently in tray on Windows login (--tray) with 0% background CPU.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="start_minimized"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_close_tray">Minimize to tray on close (✕)</div>
                    <div class="s-desc" data-i18n="s_close_tray_desc">Hide ProcRay to the system tray instead of exiting when closing the window.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="close_to_tray"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_min_tray">Minimize to tray on minimize (_)</div>
                    <div class="s-desc" data-i18n="s_min_tray_desc">Send ProcRay straight to the tray instead of keeping a taskbar button.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="minimize_to_tray"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_show_tray">Always show system tray icon</div>
                    <div class="s-desc" data-i18n="s_show_tray_desc">Keep quick-access icon in the notification area even when the window is open.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="show_tray_icon"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_tray_mode">System tray icon mode</div>
                    <div class="s-desc" data-i18n="s_tray_mode_desc">Display a live bar or numeric metric directly in the taskbar tray (dynamic GDI, taskbar-theme aware).</div>
                  </div>
                  <div class="s-ctrl">
                    <select class="s-select" data-setting="tray_icon_mode">
                      <option value="logo" data-i18n="tray_opt_logo">ProcRay Logo</option>
                      <option value="cpu_bar" data-i18n="tray_opt_bar">CPU Load Bar</option>
                      <option value="cpu_pct" data-i18n="tray_opt_cpu_pct">CPU Load (%)</option>
                      <option value="ram_pct" data-i18n="tray_opt_ram_pct">RAM Usage (%)</option>
                      <option value="gpu_temp" data-i18n="tray_opt_gpu_temp">GPU Temp (°C)</option>
                      <option value="cpu_temp" data-i18n="tray_opt_cpu_temp">CPU Temp (°C)</option>
                    </select>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_tray_tip">Live metrics in tray tooltip</div>
                    <div class="s-desc" data-i18n="s_tray_tip_desc">Show CPU %, RAM %, GPU °C and Disk °C when hovering over the tray icon.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="tray_live_tooltip"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_topmost">Always on top</div>
                    <div class="s-desc" data-i18n="s_topmost_desc">Keep ProcRay pinned above other windows during live debugging.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="always_on_top"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_remember_bounds">Remember window size &amp; position</div>
                    <div class="s-desc" data-i18n="s_remember_bounds_desc">Restore previous window placement and maximized state on restart.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="remember_window_bounds"><span class="switch-track"></span></label>
                  </div>
                </div>
              </div>
            </div>

            <!-- 2. APPEARANCE & LANGUAGE -->
            <div class="s-section" id="sec-appearance">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_appearance">Appearance &amp; Language</span>
                <span class="s-sec-sub" data-i18n="s_appearance_sub">Theme sync, localization &amp; layout density</span>
              </div>
              <div class="s-card">
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_theme">Color theme</div>
                    <div class="s-desc" id="themeDesc">Syncs live with Windows Dark/Light mode or locks to a chosen palette.</div>
                  </div>
                  <div class="s-ctrl">
                    <div class="seg" data-seg="theme">
                      <button data-val="auto" data-i18n="opt_auto">Auto</button>
                      <button data-val="dark" data-i18n="opt_dark">Dark</button>
                      <button data-val="light" data-i18n="opt_light">Light</button>
                    </div>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_lang">Interface language</div>
                    <div class="s-desc" id="langDesc">Applies immediately to the app interface, tray menu, and native file dialogs.</div>
                  </div>
                  <div class="s-ctrl">
                    <select class="s-select" id="selLanguage" data-setting="language">
                      <option value="auto" data-i18n="opt_lang_auto">Auto (System)</option>
                      <option value="en">English</option>
                      <option value="ru">Русский</option>
                      <option value="uk">Українська</option>
                      <option value="de">Deutsch</option>
                      <option value="es">Español</option>
                      <option value="zh">简体中文</option>
                    </select>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_compact">Compact table rows</div>
                    <div class="s-desc" data-i18n="s_compact_desc">Denser spacing to display more processes and sockets on screen.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="compact_rows"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_icons">Show native .exe app icons</div>
                    <div class="s-desc" data-i18n="s_icons_desc">Extract and cache executable icons via Windows WIC. Disable for minimal overhead.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="show_process_icons"><span class="switch-track"></span></label>
                  </div>
                </div>
              </div>
            </div>

            <!-- 3. HARDWARE & DASHBOARD WIDGETS -->
)HTML";

    static constexpr const char* kBodyHtmlWidgets = R"HTML(
            <div class="s-section" id="sec-widgets">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_widgets">Hardware &amp; Widgets</span>
                <span class="s-sec-sub" data-i18n="s_widgets_sub">Choose visible dashboard cards &amp; hardware sensors</span>
              </div>
              <div class="s-card">
                <div class="widget-grid">
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_cpu">CPU Card</div><div class="widget-item-sub" data-i18n="w_cpu_sub">Load %, clock &amp; cores</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_cpu"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_cpu_temp">CPU Temperature</div><div class="widget-item-sub" data-i18n="w_cpu_temp_sub">Hybrid Ring 3 (HWiNFO / LHM / ACPI)</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_cpu_temp"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_ram">RAM Card</div><div class="widget-item-sub" data-i18n="w_ram_sub">Physical memory usage</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_ram"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_gpu">GPU Card</div><div class="widget-item-sub" data-i18n="w_gpu_sub">Load %, VRAM &amp; temp</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_gpu"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_gpu_temp">GPU Temperature</div><div class="widget-item-sub" data-i18n="w_gpu_temp_sub">Dedicated °C, power &amp; fan card</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_gpu_temp"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_disk">SSD / HDD Card</div><div class="widget-item-sub" data-i18n="w_disk_sub">Active % &amp; R/W speed</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_disk"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_disk_temp">Disk Temperature</div><div class="widget-item-sub" data-i18n="w_disk_temp_sub">Hottest NVMe / SATA drive °C</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_disk_temp"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_net">Network Card</div><div class="widget-item-sub" data-i18n="w_net_sub">Live download &amp; upload</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_net"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_procs">Processes Card</div><div class="widget-item-sub" data-i18n="w_procs_sub">Total count &amp; freezes</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_procs"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_ports">Listening Ports Card</div><div class="widget-item-sub" data-i18n="w_ports_sub">Open sockets shortcut</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_ports"><span class="switch-track"></span></label>
                  </div>
                  <div class="widget-item">
                    <div><div class="widget-item-name" data-i18n="w_battery">Power &amp; Uptime Card</div><div class="widget-item-sub" data-i18n="w_battery_sub">Battery % / AC &amp; uptime</div></div>
                    <label class="switch"><input type="checkbox" data-setting="kpi_battery"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_hw_gpu">Monitor GPUs (DXGI / PDH / NVML)</div>
                    <div class="s-desc" data-i18n="s_hw_gpu_desc">Collect live GPU utilization, VRAM usage, and discrete/integrated adapter metrics.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="hw_gpu"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_hw_disks">Monitor SSD, NVMe &amp; HDD drives</div>
                    <div class="s-desc" data-i18n="s_hw_disks_desc">Track per-drive active %, Read/Write speed, media type, and partition free space.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="hw_disks"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_hw_net">Monitor active network adapters</div>
                    <div class="s-desc" data-i18n="s_hw_net_desc">Track live Ethernet and Wi-Fi throughput via GetIfTable2.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="hw_network"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_hw_sensors">Read temperatures, power &amp; clocks</div>
                    <div class="s-desc" data-i18n="s_hw_sensors_desc">Show GPU °C / W / Fan / MHz (NVML) and NVMe/SATA drive temperature where supported.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="hw_sensors"><span class="switch-track"></span></label>
                  </div>
                </div>
              </div>
            </div>

            <!-- 4. MONITORING & PERFORMANCE -->
            <div class="s-section" id="sec-monitoring">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_monitoring">Monitoring</span>
                <span class="s-sec-sub" data-i18n="s_monitoring_sub">Telemetry cadence &amp; table defaults</span>
              </div>
              <div class="s-card">
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_poll">Refresh interval</div>
                    <div class="s-desc" data-i18n="s_poll_desc">How often live CPU, RAM, Disk I/O, and sockets are sampled.</div>
                  </div>
                  <div class="s-ctrl">
                    <div class="seg" data-seg="poll_ms">
                      <button data-val="1000">1s</button>
                      <button data-val="2000">2s</button>
                      <button data-val="5000">5s</button>
                      <button data-val="0" data-i18n="pause">Pause</button>
                    </div>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_pause_min">Pause polling while minimized or in tray</div>
                    <div class="s-desc" data-i18n="s_pause_min_desc">Stops background telemetry ticks when window is hidden (0.0% idle CPU).</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="pause_when_minimized"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_max_procs">Max displayed processes</div>
                    <div class="s-desc" data-i18n="s_max_procs_desc">Upper limit of rows rendered in the Processes table per refresh tick.</div>
                  </div>
                  <div class="s-ctrl">
                    <div class="seg" data-seg="max_processes">
                      <button data-val="80">80</button>
                      <button data-val="160">160</button>
                      <button data-val="300">300</button>
                      <button data-val="500">500</button>
                    </div>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_def_tab">Default startup view</div>
                    <div class="s-desc" data-i18n="s_def_tab_desc">Tab opened automatically when ProcRay starts.</div>
                  </div>
                  <div class="s-ctrl">
                    <select class="s-select" data-setting="default_tab">
                      <option value="processes" data-i18n="tab_processes">Processes</option>
                      <option value="hardware" data-i18n="tab_hardware">Hardware</option>
                      <option value="locks" data-i18n="tab_locks">File Unlocker</option>
                      <option value="ports" data-i18n="tab_ports">Port Radar</option>
                      <option value="mcp" data-i18n="tab_mcp">AI / MCP</option>
                    </select>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_def_sort">Default process sort order</div>
                    <div class="s-desc" data-i18n="s_def_sort_desc">Initial sort column for the Processes list.</div>
                  </div>
                  <div class="s-ctrl">
                    <select class="s-select" data-setting="default_sort">
                      <option value="cpu" data-i18n="col_cpu">CPU %</option>
                      <option value="ram" data-i18n="col_ram">Private RAM</option>
                      <option value="io" data-i18n="col_io">Disk I/O</option>
                      <option value="pid" data-i18n="col_pid">PID</option>
                      <option value="name" data-i18n="col_process">Process</option>
                    </select>
                  </div>
                </div>
              </div>
            </div>

            <!-- 4. SAFETY & PRIVACY -->
)HTML";

    static constexpr const char* kBodyHtml3 = R"HTML(
            <div class="s-section" id="sec-safety">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_safety">Safety &amp; Privacy</span>
                <span class="s-sec-sub" data-i18n="s_safety_sub">Termination guard, path masking &amp; privileges</span>
              </div>
              <div class="s-card">
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_confirm_kill">Require 2-click confirmation before ending processes</div>
                    <div class="s-desc" data-i18n="s_confirm_kill_desc">Arms End Process / Free Port / Unlock buttons for 3.5 seconds before terminating.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="confirm_kill"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_privacy">Privacy Mode (mask Windows username)</div>
                    <div class="s-desc" data-i18n="s_privacy_desc">Replaces C:\Users\&lt;you&gt; with C:\Users\dev across paths for screenshots &amp; streams.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="privacy_mode"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_priv_level">Privilege level</div>
                    <div class="s-desc" data-i18n="s_priv_level_desc">Administrator mode unlocks loaded DLL inspection and termination for elevated processes.</div>
                  </div>
                  <div class="s-ctrl">
                    <span class="pill muted" id="settingsPrivPill">Standard</span>
                    <button class="btn sm" id="btnSettingsElevate" data-i18n="run_as_admin">Run as Admin ↑</button>
                  </div>
                </div>
              </div>
            </div>

            <!-- 5. UPDATES -->
            <div class="s-section" id="sec-updates">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_updates">Updates</span>
                <span class="s-sec-sub" data-i18n="s_updates_sub">GitHub Releases with SHA-256 verification</span>
              </div>
              <div class="s-card">
                <div class="upd-banner">
                  <div class="upd-top">
                    <div class="upd-meta">
                      <span class="upd-ver" id="updCurrentVer">ProcRay v1.5.0</span>
                      <span class="pill muted" id="updStatusPill" data-i18n="upd_idle">Ready to check</span>
                    </div>
                    <div class="upd-actions">
                      <button class="btn sm" id="btnCheckUpdate" data-i18n="upd_check_btn">Check for Updates</button>
                      <button class="btn sm primary" id="btnDownloadUpdate" style="display:none" data-i18n="upd_dl_btn">Download &amp; Install</button>
                      <button class="btn sm primary" id="btnApplyUpdate" style="display:none" data-i18n="upd_apply_btn">Restart &amp; Apply</button>
                      <button class="btn sm" id="btnOpenRelease" style="display:none" data-i18n="upd_release_notes">Release Notes ↗</button>
                    </div>
                  </div>
                  <div class="s-desc" id="updStatusText" data-i18n="upd_desc_idle">Checks official ring3labs/procray GitHub Releases over HTTPS and verifies SHA256SUMS.txt before replacing procray.exe.</div>
                  <div class="upd-prog-wrap" id="updProgWrap">
                    <div class="upd-bar"><div class="upd-fill" id="updProgFill"></div></div>
                    <div class="upd-prog-text"><span id="updProgLabel">0%</span><span id="updProgBytes">0 KB</span></div>
                  </div>
                  <div class="upd-hash" id="updHashLine" style="display:none"></div>
                  <div class="upd-notes-bar" id="updNotesBar">
                    <span id="updNotesLangLabel"></span>
                    <button type="button" class="upd-link-btn" id="btnToggleNotesLang"></button>
                  </div>
                  <pre class="upd-notes" id="updNotesBox"></pre>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_auto_check">Check for updates automatically</div>
                    <div class="s-desc" data-i18n="s_auto_check_desc">Queries GitHub Releases on launch and every 12 hours. Turn off for 100% offline use.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="auto_check_updates"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_auto_dl">Auto-download verified updates in background</div>
                    <div class="s-desc" data-i18n="s_auto_dl_desc">Pre-downloads and verifies SHA-256 automatically; waits for your click to restart.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="auto_download_updates"><span class="switch-track"></span></label>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_notify_updates">Show update notifications</div>
                    <div class="s-desc" data-i18n="s_notify_updates_desc">Displays a notification card inside ProcRay and a Windows tray alert when running in background.</div>
                  </div>
                  <div class="s-ctrl">
                    <label class="switch"><input type="checkbox" data-setting="notify_updates"><span class="switch-track"></span></label>
                  </div>
                </div>
              </div>
            </div>

            <!-- 6. DATA & ABOUT -->
            <div class="s-section" id="sec-about">
              <div class="s-sec-hdr">
                <span class="s-sec-title" data-i18n="s_nav_about">Data &amp; About</span>
                <span class="s-sec-sub" data-i18n="s_about_sub">Local config storage &amp; build info</span>
              </div>
              <div class="s-card">
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_cfg_file">Settings file</div>
                    <div class="s-path-chip" id="settingsPathText">settings.json</div>
                  </div>
                  <div class="s-ctrl">
                    <button class="btn sm" id="btnOpenConfigDir" data-i18n="s_open_folder">Open Folder</button>
                  </div>
                </div>
                <div class="s-row">
                  <div class="s-info">
                    <div class="s-label" data-i18n="s_reset">Reset all settings</div>
                    <div class="s-desc" data-i18n="s_reset_desc">Restores factory defaults and removes the Windows startup entry.</div>
                  </div>
                  <div class="s-ctrl">
                    <button class="btn sm danger" id="btnResetSettings" data-i18n="s_reset_btn">Reset Defaults</button>
                  </div>
                </div>
                <div class="about-box">
                  <div class="about-left">
                    <svg width="28" height="28" viewBox="0 0 1024 1024" aria-hidden="true">
                      <rect x="32" y="32" width="960" height="960" rx="224" fill="#18181F" stroke="#2C2C38" stroke-width="24"/>
                      <g transform="translate(81.92 81.92) scale(0.84)">
                        <path fill="#FAFAFA" fill-rule="evenodd" d="M 264 184 L 532 184 A 228 228 0 0 1 532 640 L 396 640 L 396 840 L 264 840 Z M 396 316 L 396 508 L 532 508 A 96 96 0 0 0 532 316 Z" clip-path="url(#pTop)"/>
                        <path fill="#B4B4BE" fill-rule="evenodd" d="M 264 184 L 532 184 A 228 228 0 0 1 532 640 L 396 640 L 396 840 L 264 840 Z M 396 316 L 396 508 L 532 508 A 96 96 0 0 0 532 316 Z" clip-path="url(#pMid)"/>
                        <path fill="#686875" fill-rule="evenodd" d="M 264 184 L 532 184 A 228 228 0 0 1 532 640 L 396 640 L 396 840 L 264 840 Z M 396 316 L 396 508 L 532 508 A 96 96 0 0 0 532 316 Z" clip-path="url(#pBot)"/>
                      </g>
                    </svg>
                    <div>
                      <div class="about-title" id="aboutTitle">ProcRay v1.5.0 · ring3labs</div>
                      <div class="about-sub" data-i18n="s_about_meta">Native Windows x64 C++20 · Pure Ring 3 · Zero Telemetry · MIT License</div>
                    </div>
                  </div>
                  <div class="s-ctrl">
                    <button class="btn sm" id="btnLinkGithub">GitHub ↗</button>
                    <button class="btn sm" id="btnLinkSite">ring3labs.dev ↗</button>
                  </div>
                </div>
              </div>
            </div>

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
<div class="upd-notice" id="updNotice" role="status" aria-live="polite">
  <div class="upd-notice-hdr">
    <div class="upd-notice-title-wrap">
      <span class="upd-notice-dot" aria-hidden="true"></span>
      <span class="upd-notice-title" id="updNoticeTitle"></span>
    </div>
    <button type="button" class="upd-notice-x" id="btnUpdNoticeClose" aria-label="Dismiss">✕</button>
  </div>
  <div class="upd-notice-meta" id="updNoticeMeta"></div>
  <div class="upd-notice-snippet" id="updNoticeSnippet"></div>
  <div class="upd-prog-wrap" id="updNoticeProg">
    <div class="upd-bar"><div class="upd-fill" id="updNoticeFill"></div></div>
    <div class="upd-prog-text"><span id="updNoticePct">0%</span><span id="updNoticeBytes">0 KB</span></div>
  </div>
  <div class="upd-notice-actions">
    <button type="button" class="btn sm primary" id="btnUpdNoticeAct"></button>
    <button type="button" class="btn sm" id="btnUpdNoticeDetails" data-i18n="upd_notice_details">What's New</button>
    <button type="button" class="btn sm" id="btnUpdNoticeLater" data-i18n="upd_notice_later">Later</button>
  </div>
</div>
<div class="toast" id="toast"></div>
)HTML";

    static constexpr const char* kI18nJs1 = R"JS(<script>
(() => {
  const I18N = {
    en: {
      run_as_admin: 'Run as Admin ↑', admin: 'ADMIN', standard_user: 'Standard',
      elevated_title: 'Running with Administrator privileges',
      elevate_title: 'Click to restart ProcRay as Administrator',
      privacy_btn: 'Privacy', privacy_title: 'Mask Windows username in file paths',
      pause: 'Pause', kpi_cpu: 'CPU Load', kpi_ram: 'Physical RAM', kpi_procs: 'Processes',
      kpi_ports: 'Listening Ports', kpi_ports_sub: 'Click to open Port Radar →',
      logical_cores: '{n} cores', all_responsive: 'All GUI apps responsive',
      apps_frozen: '{n} app(s) not responding', frozen_badge: '{n} FROZEN',
      tab_processes: 'Processes', tab_locks: 'File Unlocker', tab_ports: 'Port Radar',
      tab_mcp: 'AI / MCP', tab_settings: 'Settings',
      search_ph: 'Filter process, PID, port, or path...',
      search_settings_ph: 'Filter settings...',
      col_process: 'Process', col_pid: 'PID', col_cpu: 'CPU %', col_ram: 'Private RAM',
      col_io: 'Disk I/O', col_status: 'Status', col_proto: 'Proto', col_local: 'Local Endpoint',
      col_remote: 'Remote', col_state: 'State', col_proc_pid: 'Process / PID', col_action: 'Action',
      status_frozen: 'FROZEN', status_system: 'SYSTEM', status_ok: 'OK',
      protected_sys: 'Protected / System',
      lock_title: 'Who holds a lock on this file or folder?',
      lock_desc: 'Uses Windows Restart Manager + loaded module prefix scan. Drop any file/folder onto the window or pick below.',
      lock_ph: 'e.g. D:\\project\\build or C:\\temp\\locked.db',
      pick_file: 'Pick File', pick_folder: 'Pick Folder', scan_locks: 'Scan Locks',
      lock_empty: 'Choose or drop a file or build folder to find every process holding it open.',
      lock_none: 'No active file or module locks detected on this path.',
      lock_summary: 'Scanned {files} file(s){trunc} in {path} — {count} locking process(es)',
      lock_trunc: ' (first 128 files)',
      reveal: 'Reveal', unlock_end: 'Unlock (End)', free_port: 'Free Port',
      ports_listen: 'Listening', ports_estab: 'Established', ports_all: 'All Sockets',
      refresh_ports: 'Refresh Ports', no_ports: 'No matching ports.',
      mcp_cfg_title: 'MCP SERVER CONFIG (Claude Code · Cursor · Antigravity)',
      copy_json: 'Copy JSON', cli_title: 'CLI CHEAT-SHEET', copy: 'Copy',
      mcp_tools_hdr: '6 Built-In MCP Tools (Zero External Deps)',
      mcp_t1: 'Live CPU %, RAM usage, hung GUI alerts, and top 10 consumers.',
      mcp_t2: 'Filter and sort processes by CPU, private RAM, or Disk I/O.',
      mcp_t3: 'Resolve which PID owns any TCP/UDP port (IPv4 & IPv6).',
      mcp_t4: 'Restart Manager + module scan for locked files or build folders.',
      mcp_t5: 'Deep X-ray of a PID: full path, memory, I/O, open ports, DLLs.',
      mcp_t6: 'Guarded termination (critical Windows system PIDs are blocked).',
      open_loc: 'Open Location', end_proc: 'End Process', sys_protected: 'System Protected',
      confirm_q: 'Confirm?', working_set: 'Working Set', disk_read: 'Disk Read', disk_write: 'Disk Write',
      open_ports: 'Open Ports ({n})', no_sockets: 'No open sockets',
      loaded_dlls: 'Loaded DLL Modules ({n}{denied})', admin_for_full: ' — Run as Admin for full list',
      unavailable: 'Unavailable', threads_lbl: '{n} threads',
      s_nav_title: 'Preferences', s_nav_general: 'General & Startup', s_nav_appearance: 'Appearance & Language',
      s_nav_monitoring: 'Monitoring', s_nav_safety: 'Safety & Privacy', s_nav_updates: 'Updates',
      s_nav_about: 'Data & About',
      s_general_sub: 'Startup, system tray & window behavior',
      s_autostart: 'Launch ProcRay at Windows startup',
      s_autostart_blocked: 'Disabled in Task Manager',
      s_autostart_desc: 'Registers ProcRay in current user Run key (HKCU) with no background service.',
      s_start_min: 'Start minimized to system tray',
      s_start_min_desc: 'Starts silently in tray on Windows login (--tray) with 0% background CPU.',
      s_close_tray: 'Minimize to tray on close (✕)',
      s_close_tray_desc: 'Hide ProcRay to the system tray instead of exiting when closing the window.',
      s_min_tray: 'Minimize to tray on minimize (_)',
      s_min_tray_desc: 'Send ProcRay straight to the tray instead of keeping a taskbar button.',
      s_show_tray: 'Always show system tray icon',
      s_show_tray_desc: 'Keep quick-access icon in the notification area even when the window is open.',
      s_topmost: 'Always on top',
      s_topmost_desc: 'Keep ProcRay pinned above other windows during live debugging.',
      s_remember_bounds: 'Remember window size & position',
      s_remember_bounds_desc: 'Restore previous window placement and maximized state on restart.',
      s_appearance_sub: 'Theme sync, localization & layout density',
      s_theme: 'Color theme',
      s_theme_desc_auto: 'Following Windows theme ({sys}). Switches automatically when Windows changes.',
      s_theme_desc_fixed: 'Locked to {mode} theme (independent of Windows settings).',
      opt_auto: 'Auto', opt_dark: 'Dark', opt_light: 'Light', opt_lang_auto: 'Auto (System)',
      s_lang: 'Interface language',
      s_lang_desc_auto: 'Following Windows UI language ({sys}). Applies to UI, tray menu & dialogs.',
      s_lang_desc_fixed: 'Applies immediately to the app interface, tray menu, and native file dialogs.',
      s_compact: 'Compact table rows',
      s_compact_desc: 'Denser spacing to display more processes and sockets on screen.',
      s_icons: 'Show native .exe app icons',
      s_icons_desc: 'Extract and cache executable icons via Windows WIC. Disable for minimal overhead.',
      s_monitoring_sub: 'Telemetry cadence & table defaults',
      s_poll: 'Refresh interval', s_poll_desc: 'How often live CPU, RAM, Disk I/O, and sockets are sampled.',
      s_pause_min: 'Pause polling while minimized or in tray',
      s_pause_min_desc: 'Stops background telemetry ticks when window is hidden (0.0% idle CPU).',
      s_max_procs: 'Max displayed processes',
      s_max_procs_desc: 'Upper limit of rows rendered in the Processes table per refresh tick.',
      s_def_tab: 'Default startup view', s_def_tab_desc: 'Tab opened automatically when ProcRay starts.',
      s_def_sort: 'Default process sort order', s_def_sort_desc: 'Initial sort column for the Processes list.',
      s_safety_sub: 'Termination guard, path masking & privileges',
      s_confirm_kill: 'Require 2-click confirmation before ending processes',
      s_confirm_kill_desc: 'Arms End Process / Free Port / Unlock buttons for 3.5 seconds before terminating.',
      s_privacy: 'Privacy Mode (mask Windows username)',
      s_privacy_desc: 'Replaces C:\\Users\\<you> with C:\\Users\\dev across paths for screenshots & streams.',
      s_priv_level: 'Privilege level',
      s_priv_level_desc: 'Administrator mode unlocks loaded DLL inspection and termination for elevated processes.',
      s_updates_sub: 'GitHub Releases with SHA-256 verification',
      upd_idle: 'Ready to check', upd_checking: 'Checking...', upd_up_to_date: 'Up to date',
      upd_available: 'v{ver} available', upd_downloading: 'Downloading...', upd_ready: 'Ready to install',
      upd_error: 'Check failed', upd_check_btn: 'Check for Updates', upd_dl_btn: 'Download & Install',
      upd_apply_btn: 'Restart & Apply', upd_release_notes: 'Release Notes ↗',
      upd_desc_idle: 'Checks official ring3labs/procray GitHub Releases over HTTPS and verifies SHA256SUMS.txt before replacing procray.exe.',
      upd_desc_checking: 'Contacting GitHub Releases API over HTTPS...',
      upd_desc_latest: 'You are running the latest version (v{ver}).',
      upd_desc_avail: 'ProcRay v{ver} is available ({size}). Downloaded binary is verified via SHA-256 before installation.',
      upd_desc_ready: 'ProcRay v{ver} is downloaded and verified. Click Restart & Apply to swap the binary cleanly.',
      upd_sha_ok: 'SHA-256 verified: {hash}', upd_sha_unverified: 'SHA-256: {hash}',
      s_auto_check: 'Check for updates automatically',
      s_auto_check_desc: 'Queries GitHub Releases on launch and every 12 hours. Turn off for 100% offline use.',
      s_auto_dl: 'Auto-download verified updates in background',
      s_auto_dl_desc: 'Pre-downloads and verifies SHA-256 automatically; waits for your click to restart.',
      s_about_sub: 'Local config storage & build info',
      s_cfg_file: 'Settings file', s_open_folder: 'Open Folder',
      s_reset: 'Reset all settings', s_reset_desc: 'Restores factory defaults and removes the Windows startup entry.',
      s_reset_btn: 'Reset Defaults', s_reset_confirm: 'Confirm Reset?',
      s_about_meta: 'Native Windows x64 C++20 · Pure Ring 3 · Zero Telemetry · MIT License',
      toast_enter_path: 'Enter or pick a file/folder path first.',
      toast_privacy_on: 'Privacy Mode ON: usernames masked in paths.',
      toast_privacy_off: 'Privacy Mode OFF.',
      toast_mcp_copied: 'MCP config copied to clipboard.',
      toast_cli_copied: 'CLI commands copied.',
      toast_proc_exited: 'Process exited.',
      toast_terminated: 'Terminated {name}',
      toast_revealed: 'Opened in File Explorer.',
      toast_reveal_failed: 'File path not accessible.',
      toast_elevate_cancelled: 'Administrator elevation was cancelled.',
      toast_settings_reset: 'Settings restored to defaults.',
      toast_up_to_date: 'ProcRay is up to date.',
      toast_update_found: 'Update v{ver} available!',
      win_min: 'Minimize', win_max: 'Maximize', win_restore: 'Restore',
      win_close: 'Close', win_close_tray: 'Close to Tray'
    }
  };
)JS";

    static constexpr const char* kI18nJs1Ru = R"JS(
  I18N.ru = {
      run_as_admin: 'От имени Админа ↑', admin: 'АДМИН', standard_user: 'Обычный',
      elevated_title: 'Запущено с правами администратора',
      elevate_title: 'Перезапустить ProcRay от имени администратора',
      privacy_btn: 'Приватность', privacy_title: 'Скрыть имя пользователя Windows в путях',
      pause: 'Пауза', kpi_cpu: 'Нагрузка ЦП', kpi_ram: 'Память (ОЗУ)', kpi_procs: 'Процессы',
      kpi_ports: 'Открытые порты', kpi_ports_sub: 'Открыть Радар портов →',
      logical_cores: '{n} ядер', all_responsive: 'Все окна отвечают',
      apps_frozen: 'Зависло приложений: {n}', frozen_badge: 'ЗАВИСЛО: {n}',
      tab_processes: 'Процессы', tab_locks: 'Разблокировка', tab_ports: 'Радар портов',
      tab_mcp: 'AI / MCP', tab_settings: 'Настройки',
      search_ph: 'Поиск процесса, PID, порта или пути...',
      search_settings_ph: 'Поиск по настройкам...',
      col_process: 'Процесс', col_pid: 'PID', col_cpu: 'ЦП %', col_ram: 'Память (Private)',
      col_io: 'Диск I/O', col_status: 'Статус', col_proto: 'Прот.', col_local: 'Локальный адрес',
      col_remote: 'Удалённый', col_state: 'Состояние', col_proc_pid: 'Процесс / PID', col_action: 'Действие',
      status_frozen: 'ЗАВИС', status_system: 'СИСТЕМА', status_ok: 'ОК',
      protected_sys: 'Системный / Защищён',
      lock_title: 'Какой процесс блокирует этот файл или папку?',
      lock_desc: 'Использует Windows Restart Manager и скан загруженных модулей. Перетащите файл/папку в окно или выберите ниже.',
      lock_ph: 'Например: D:\\project\\build или C:\\temp\\locked.db',
      pick_file: 'Выбрать файл', pick_folder: 'Выбрать папку', scan_locks: 'Сканировать',
      lock_empty: 'Выберите или перетащите файл или папку сборки, чтобы найти все удерживающие процессы.',
      lock_none: 'Активных блокировок файла или модулей по этому пути не найдено.',
      lock_summary: 'Проверено файлов: {files}{trunc} в {path} — блокирующих процессов: {count}',
      lock_trunc: ' (первые 128 файлов)',
      reveal: 'Показать', unlock_end: 'Разблокировать', free_port: 'Освободить',
      ports_listen: 'Слушающие', ports_estab: 'Активные', ports_all: 'Все сокеты',
      refresh_ports: 'Обновить порты', no_ports: 'Подходящие порты не найдены.',
      mcp_cfg_title: 'КОНФИГ MCP-СЕРВЕРА (Claude Code · Cursor · Antigravity)',
      copy_json: 'Копировать JSON', cli_title: 'ШПАРГАЛКА CLI', copy: 'Копировать',
      mcp_tools_hdr: '6 встроенных MCP-инструментов (без зависимостей)',
      mcp_t1: 'Загрузка ЦП, ОЗУ, зависшие окна и топ-10 процессов.',
      mcp_t2: 'Фильтрация и сортировка процессов по ЦП, памяти и диску.',
      mcp_t3: 'Определение PID владельца любого TCP/UDP порта (IPv4/IPv6).',
      mcp_t4: 'Restart Manager + скан DLL для заблокированных файлов и папок.',
      mcp_t5: 'Глубокий анализ PID: путь, память, диск, порты и список DLL.',
      mcp_t6: 'Защищённое завершение (критические PID Windows заблокированы).',
      open_loc: 'Открыть папку', end_proc: 'Завершить', sys_protected: 'Защищён системой',
      confirm_q: 'Точно?', working_set: 'Рабочий набор', disk_read: 'Чтение диска', disk_write: 'Запись диска',
      open_ports: 'Открытые порты ({n})', no_sockets: 'Нет открытых сокетов',
      loaded_dlls: 'Загруженные DLL ({n}{denied})', admin_for_full: ' — запустите от Админа для полного списка',
      unavailable: 'Недоступно', threads_lbl: 'потоков: {n}',
      s_nav_title: 'Параметры', s_nav_general: 'Общие и запуск', s_nav_appearance: 'Оформление и язык',
      s_nav_monitoring: 'Мониторинг', s_nav_safety: 'Безопасность', s_nav_updates: 'Обновления',
      s_nav_about: 'Данные и о программе',
      s_general_sub: 'Автозапуск, системный трей и поведение окна',
      s_autostart: 'Запускать ProcRay вместе с Windows',
      s_autostart_blocked: 'Отключено в Диспетчере задач',
      s_autostart_desc: 'Добавляет ProcRay в автозагрузку текущего пользователя (HKCU\\...\\Run) без фоновых служб.',
      s_start_min: 'Запускать свёрнутым в системный трей',
      s_start_min_desc: 'При автозапуске открывается скрыто в трее (--tray) с 0% нагрузки на ЦП.',
      s_close_tray: 'Сворачивать в трей при закрытии (✕)',
      s_close_tray_desc: 'Скрывает окно в системный трей вместо полного выхода из программы.',
      s_min_tray: 'Сворачивать в трей при минимизации (_)',
      s_min_tray_desc: 'Убирает окно напрямую в трей вместо панели задач.',
      s_show_tray: 'Всегда показывать значок в трее',
      s_show_tray_desc: 'Держит иконку быстрого доступа в области уведомлений, даже когда окно открыто.',
      s_topmost: 'Поверх всех окон',
      s_topmost_desc: 'Закрепляет окно ProcRay поверх других приложений во время отладки.',
      s_remember_bounds: 'Запоминать размер и положение окна',
      s_remember_bounds_desc: 'Восстанавливает позицию и развёрнутое состояние окна при следующем запуске.',
      s_appearance_sub: 'Автотема Windows, языки и плотность списков',
      s_theme: 'Тема оформления',
      s_theme_desc_auto: 'Следует за темой Windows ({sys}). Переключается мгновенно при смене в системе.',
      s_theme_desc_fixed: 'Закреплена тема: {mode} (независимо от настроек Windows).',
      opt_auto: 'Авто', opt_dark: 'Тёмная', opt_light: 'Светлая', opt_lang_auto: 'Авто (система)',
      s_lang: 'Язык интерфейса',
      s_lang_desc_auto: 'Определён по языку Windows ({sys}). Применяется к интерфейсу, трею и диалогам.',
      s_lang_desc_fixed: 'Мгновенно меняет язык интерфейса, меню трея и системных диалогов выбора файлов.',
      s_compact: 'Компактные строки таблиц',
      s_compact_desc: 'Уменьшает отступы, чтобы видеть больше процессов и портов на одном экране.',
      s_icons: 'Показывать иконки .exe приложений',
      s_icons_desc: 'Извлекает и кэширует родные иконки через Windows WIC.',
      s_monitoring_sub: 'Частота опроса и настройки таблиц',
      s_poll: 'Интервал обновления', s_poll_desc: 'Как часто обновляются ЦП, ОЗУ, диск I/O и сокеты.',
      s_pause_min: 'Ставить опрос на паузу при сворачивании',
      s_pause_min_desc: 'Полностью останавливает фоновый опрос в трее (0.0% нагрузки ЦП).',
      s_max_procs: 'Максимум процессов в таблице',
      s_max_procs_desc: 'Лимит строк, отображаемых на вкладке «Процессы».',
      s_def_tab: 'Стартовая вкладка', s_def_tab_desc: 'Какой раздел открывать сразу при запуске ProcRay.',
      s_def_sort: 'Сортировка процессов по умолчанию', s_def_sort_desc: 'Начальный столбец сортировки таблицы процессов.',
      s_safety_sub: 'Защита от случайного закрытия и приватность',
      s_confirm_kill: 'Подтверждение в 2 клика перед завершением',
      s_confirm_kill_desc: 'Требует повторного нажатия «Точно?» (3.5 сек) перед завершением процесса или освобождением порта.',
      s_privacy: 'Режим приватности (скрывать имя пользователя)',
      s_privacy_desc: 'Заменяет C:\\Users\\<имя> на C:\\Users\\dev в путях — удобно для скриншотов и стримов.',
      s_priv_level: 'Уровень прав',
      s_priv_level_desc: 'Права администратора открывают список всех DLL и управление системными/привилегированными процессами.',
      s_updates_sub: 'Автообновление из GitHub Releases с проверкой SHA-256',
      upd_idle: 'Готово к проверке', upd_checking: 'Проверка...', upd_up_to_date: 'Актуальная версия',
      upd_available: 'Доступна v{ver}', upd_downloading: 'Загрузка...', upd_ready: 'Готово к установке',
      upd_error: 'Ошибка проверки', upd_check_btn: 'Проверить обновления', upd_dl_btn: 'Скачать и установить',
      upd_apply_btn: 'Перезапустить и обновить', upd_release_notes: 'Список изменений ↗',
      upd_desc_idle: 'Проверяет официальные релизы ring3labs/procray по HTTPS и сверяет SHA256SUMS.txt перед заменой procray.exe.',
      upd_desc_checking: 'Запрос к GitHub Releases API по HTTPS...',
      upd_desc_latest: 'У вас установлена последняя версия (v{ver}).',
      upd_desc_avail: 'Доступна версия ProcRay v{ver} ({size}). Бинарник проверяется по SHA-256 перед установкой.',
      upd_desc_ready: 'ProcRay v{ver} скачан и проверен. Нажмите «Перезапустить и обновить» для безопасной замены.',
      upd_sha_ok: 'SHA-256 подтверждён: {hash}', upd_sha_unverified: 'SHA-256: {hash}',
      s_auto_check: 'Проверять обновления автоматически',
      s_auto_check_desc: 'Проверяет GitHub Releases при запуске и каждые 12 часов. Отключите для полной автономности.',
      s_auto_dl: 'Автоматически скачивать обновления в фоне',
      s_auto_dl_desc: 'Скачивает и проверяет SHA-256 в фоне, но перезапуск всегда остаётся за вами.',
      s_about_sub: 'Локальный конфиг и сведения о сборке',
      s_cfg_file: 'Файл настроек', s_open_folder: 'Открыть папку',
      s_reset: 'Сбросить все настройки', s_reset_desc: 'Возвращает стандартные параметры и убирает запись из автозагрузки Windows.',
      s_reset_btn: 'Сбросить', s_reset_confirm: 'Подтвердить сброс?',
      s_about_meta: 'Нативный Windows x64 C++20 · Чистый Ring 3 · Без телеметрии · Лицензия MIT',
      toast_enter_path: 'Сначала введите или выберите путь к файлу/папке.',
      toast_privacy_on: 'Режим приватности ВКЛ: имя пользователя скрыто.',
      toast_privacy_off: 'Режим приватности ВЫКЛ.',
      toast_mcp_copied: 'Конфиг MCP скопирован в буфер обмена.',
      toast_cli_copied: 'Команды CLI скопированы.',
      toast_proc_exited: 'Процесс уже завершился.',
      toast_terminated: 'Завершён процесс: {name}',
      toast_revealed: 'Открыто в Проводнике.',
      toast_reveal_failed: 'Путь к файлу недоступен.',
      toast_elevate_cancelled: 'Запуск от имени администратора отменён.',
      toast_settings_reset: 'Настройки сброшены по умолчанию.',
      toast_up_to_date: 'Установлена последняя версия ProcRay.',
      toast_update_found: 'Доступно обновление v{ver}!',
      win_min: 'Свернуть', win_max: 'Развернуть', win_restore: 'Восстановить',
      win_close: 'Закрыть', win_close_tray: 'Свернуть в трей'
  };
)JS";

    static constexpr const char* kI18nJs2 = R"JS(
  Object.assign(I18N, {
    uk: {
      run_as_admin: 'Від імені Адміна ↑', admin: 'АДМІН', standard_user: 'Звичайний',
      privacy_btn: 'Приватність', pause: 'Пауза',
      kpi_cpu: 'Навантаження ЦП', kpi_ram: 'Оперативна памʼять', kpi_procs: 'Процеси',
      kpi_ports: 'Відкриті порти', kpi_ports_sub: 'Відкрити Радар портів →',
      logical_cores: '{n} логіч. ядер', all_responsive: 'Усі вікна відповідають',
      apps_frozen: 'Зависло програм: {n}', frozen_badge: 'ЗАВИСЛО: {n}',
      tab_processes: 'Процеси', tab_locks: 'Розблокування', tab_ports: 'Радар портів',
      tab_mcp: 'AI / MCP', tab_settings: 'Налаштування',
      search_ph: 'Фільтр процесу, PID, порту чи шляху...', search_settings_ph: 'Пошук налаштувань...',
      col_process: 'Процес', col_pid: 'PID', col_cpu: 'ЦП %', col_ram: 'Памʼять', col_io: 'Диск I/O', col_status: 'Статус',
      col_proto: 'Прот.', col_local: 'Локальний', col_remote: 'Віддалений', col_state: 'Стан', col_proc_pid: 'Процес / PID', col_action: 'Дія',
      status_frozen: 'ЗАВИС', status_system: 'СИСТЕМА', status_ok: 'ОК',
      lock_title: 'Хто блокує цей файл або папку?', pick_file: 'Обрати файл', pick_folder: 'Обрати папку', scan_locks: 'Сканувати',
      reveal: 'Показати', unlock_end: 'Розблокувати', free_port: 'Звільнити',
      ports_listen: 'Слухають', ports_estab: 'Активні', ports_all: 'Усі сокети', refresh_ports: 'Оновити порти',
      open_loc: 'Відкрити папку', end_proc: 'Завершити', confirm_q: 'Точно?',
      s_nav_title: 'Параметри', s_nav_general: 'Загальні та запуск', s_nav_appearance: 'Вигляд і мова',
      s_nav_monitoring: 'Моніторинг', s_nav_safety: 'Безпека', s_nav_updates: 'Оновлення', s_nav_about: 'Дані та про програму',
      s_autostart: 'Запускати ProcRay разом із Windows', s_start_min: 'Запускати згорнутим у трей',
      s_close_tray: 'Згортати в трей при закритті (✕)', s_min_tray: 'Згортати в трей при мінімізації (_)',
      s_show_tray: 'Завжди показувати іконку в треї', s_topmost: 'Поверх усіх вікон',
      s_remember_bounds: 'Запамʼятовувати розмір і позицію вікна',
      s_theme: 'Тема оформлення', opt_auto: 'Авто', opt_dark: 'Темна', opt_light: 'Світла', opt_lang_auto: 'Авто (система)',
      s_lang: 'Мова інтерфейсу', s_compact: 'Компактні рядки таблиць', s_icons: 'Показувати іконки .exe',
      s_poll: 'Інтервал оновлення', s_pause_min: 'Пауза опитування у треї', s_max_procs: 'Максимум процесів',
      s_def_tab: 'Стартова вкладка', s_def_sort: 'Сортування за замовчуванням',
      s_confirm_kill: 'Підтвердження у 2 кліки', s_privacy: 'Режим приватності', s_priv_level: 'Рівень прав',
      upd_idle: 'Готово до перевірки', upd_checking: 'Перевірка...', upd_up_to_date: 'Актуальна версія',
      upd_available: 'Доступна v{ver}', upd_downloading: 'Завантаження...', upd_ready: 'Готово до встановлення',
      upd_check_btn: 'Перевірити оновлення', upd_dl_btn: 'Завантажити та оновити', upd_apply_btn: 'Перезапустити та застосувати',
      s_auto_check: 'Перевіряти оновлення автоматично', s_auto_dl: 'Автозавантаження перевірених оновлень',
      s_cfg_file: 'Файл налаштувань', s_open_folder: 'Відкрити папку', s_reset: 'Скинути всі налаштування',
      s_reset_btn: 'Скинути', s_reset_confirm: 'Підтвердити?',
      toast_settings_reset: 'Налаштування скинуто за замовчуванням.', toast_up_to_date: 'Установлено останню версію ProcRay.'
    },
    de: {
      run_as_admin: 'Als Admin ↑', admin: 'ADMIN', standard_user: 'Standard',
      privacy_btn: 'Privat', pause: 'Pause',
      kpi_cpu: 'CPU-Last', kpi_ram: 'Arbeitsspeicher', kpi_procs: 'Prozesse',
      kpi_ports: 'Offene Ports', kpi_ports_sub: 'Port-Radar öffnen →',
      logical_cores: '{n} logische Kerne', all_responsive: 'Alle Fenster reagieren',
      apps_frozen: '{n} App(s) reagieren nicht', frozen_badge: '{n} EINGEFROREN',
      tab_processes: 'Prozesse', tab_locks: 'Datei-Entsperrer', tab_ports: 'Port-Radar',
      tab_mcp: 'AI / MCP', tab_settings: 'Einstellungen',
      search_ph: 'Prozess, PID, Port oder Pfad filtern...', search_settings_ph: 'Einstellungen filtern...',
      col_process: 'Prozess', col_pid: 'PID', col_cpu: 'CPU %', col_ram: 'Privater RAM', col_io: 'Datenträger', col_status: 'Status',
      col_proto: 'Proto', col_local: 'Lokal', col_remote: 'Remote', col_state: 'Zustand', col_proc_pid: 'Prozess / PID', col_action: 'Aktion',
      lock_title: 'Welcher Prozess sperrt diese Datei oder diesen Ordner?', pick_file: 'Datei wählen', pick_folder: 'Ordner wählen', scan_locks: 'Scannen',
      reveal: 'Anzeigen', unlock_end: 'Entsperren', free_port: 'Freigeben',
      ports_listen: 'Lauschend', ports_estab: 'Verbunden', ports_all: 'Alle Sockets', refresh_ports: 'Aktualisieren',
      open_loc: 'Ordner öffnen', end_proc: 'Beenden', confirm_q: 'Sicher?',
      s_nav_title: 'Optionen', s_nav_general: 'Allgemein & Start', s_nav_appearance: 'Design & Sprache',
      s_nav_monitoring: 'Überwachung', s_nav_safety: 'Sicherheit & Privatsphäre', s_nav_updates: 'Updates', s_nav_about: 'Daten & Info',
      s_autostart: 'Mit Windows automatisch starten', s_start_min: 'Minimiert im Infobereich starten',
      s_close_tray: 'Beim Schließen in den Tray minimieren (✕)', s_min_tray: 'Beim Minimieren in den Tray verschieben (_)',
      s_show_tray: 'Tray-Symbol immer anzeigen', s_topmost: 'Immer im Vordergrund',
      s_remember_bounds: 'Fenstergröße & Position merken',
      s_theme: 'Farbschema', opt_auto: 'Auto', opt_dark: 'Dunkel', opt_light: 'Hell', opt_lang_auto: 'Auto (System)',
      s_lang: 'Sprache', s_compact: 'Kompakte Tabellenzeilen', s_icons: 'Native .exe-Symbole anzeigen',
      s_poll: 'Aktualisierungsintervall', s_pause_min: 'Polling im Tray pausieren', s_max_procs: 'Max. Prozesse in Tabelle',
      s_def_tab: 'Startansicht', s_def_sort: 'Standard-Sortierung',
      s_confirm_kill: '2-Klick-Bestätigung vor Beenden', s_privacy: 'Privatsphäre-Modus (Benutzername maskieren)', s_priv_level: 'Berechtigungen',
      upd_idle: 'Bereit zum Prüfen', upd_checking: 'Prüfe...', upd_up_to_date: 'Aktuell',
      upd_available: 'v{ver} verfügbar', upd_downloading: 'Lädt herunter...', upd_ready: 'Bereit zur Installation',
      upd_check_btn: 'Nach Updates suchen', upd_dl_btn: 'Herunterladen & Installieren', upd_apply_btn: 'Neu starten & Anwenden',
      s_auto_check: 'Automatisch nach Updates suchen', s_auto_dl: 'Geprüfte Updates im Hintergrund laden',
      s_cfg_file: 'Konfigurationsdatei', s_open_folder: 'Ordner öffnen', s_reset: 'Alle Einstellungen zurücksetzen',
      s_reset_btn: 'Zurücksetzen', s_reset_confirm: 'Bestätigen?',
      toast_settings_reset: 'Einstellungen auf Standard zurückgesetzt.', toast_up_to_date: 'ProcRay ist auf dem neuesten Stand.'
    },
    es: {
      run_as_admin: 'Modo Admin ↑', admin: 'ADMIN', standard_user: 'Estándar',
      privacy_btn: 'Privacidad', pause: 'Pausa',
      kpi_cpu: 'Carga CPU', kpi_ram: 'RAM Física', kpi_procs: 'Procesos',
      kpi_ports: 'Puertos en escucha', kpi_ports_sub: 'Abrir Radar de puertos →',
      logical_cores: '{n} núcleos lógicos', all_responsive: 'Todas las ventanas responden',
      apps_frozen: '{n} app(s) sin respuesta', frozen_badge: '{n} CONGELADOS',
      tab_processes: 'Procesos', tab_locks: 'Desbloqueador', tab_ports: 'Radar de puertos',
      tab_mcp: 'AI / MCP', tab_settings: 'Configuración',
      search_ph: 'Filtrar proceso, PID, puerto o ruta...', search_settings_ph: 'Filtrar configuración...',
      col_process: 'Proceso', col_pid: 'PID', col_cpu: 'CPU %', col_ram: 'RAM Privada', col_io: 'Disco I/O', col_status: 'Estado',
      lock_title: '¿Qué proceso bloquea este archivo o carpeta?', pick_file: 'Elegir archivo', pick_folder: 'Elegir carpeta', scan_locks: 'Escanear',
      reveal: 'Mostrar', unlock_end: 'Desbloquear', free_port: 'Liberar',
      ports_listen: 'Escuchando', ports_estab: 'Establecidos', ports_all: 'Todos', refresh_ports: 'Actualizar',
      open_loc: 'Abrir ubicación', end_proc: 'Finalizar', confirm_q: '¿Confirmar?',
      s_nav_title: 'Preferencias', s_nav_general: 'General e inicio', s_nav_appearance: 'Apariencia e idioma',
      s_nav_monitoring: 'Monitoreo', s_nav_safety: 'Seguridad y privacidad', s_nav_updates: 'Actualizaciones', s_nav_about: 'Datos y acerca de',
      s_autostart: 'Iniciar ProcRay con Windows', s_start_min: 'Iniciar minimizado en la bandeja',
      s_close_tray: 'Minimizar a la bandeja al cerrar (✕)', s_min_tray: 'Minimizar a la bandeja al minimizar (_)',
      s_show_tray: 'Mostrar siempre icono en la bandeja', s_topmost: 'Siempre visible encima',
      s_remember_bounds: 'Recordar tamaño y posición de ventana',
      s_theme: 'Tema de color', opt_auto: 'Auto', opt_dark: 'Oscuro', opt_light: 'Claro', opt_lang_auto: 'Auto (Sistema)',
      s_lang: 'Idioma de la interfaz', s_compact: 'Filas de tabla compactas', s_icons: 'Mostrar iconos nativos .exe',
      s_poll: 'Intervalo de actualización', s_pause_min: 'Pausar sondeo en la bandeja', s_max_procs: 'Máx. procesos mostrados',
      s_def_tab: 'Pestaña inicial', s_def_sort: 'Orden predeterminado',
      s_confirm_kill: 'Confirmación en 2 clics antes de finalizar', s_privacy: 'Modo privacidad (ocultar usuario)', s_priv_level: 'Nivel de privilegios',
      upd_idle: 'Listo para comprobar', upd_checking: 'Comprobando...', upd_up_to_date: 'Actualizado',
      upd_available: 'v{ver} disponible', upd_downloading: 'Descargando...', upd_ready: 'Listo para instalar',
      upd_check_btn: 'Buscar actualizaciones', upd_dl_btn: 'Descargar e instalar', upd_apply_btn: 'Reiniciar y aplicar',
      s_auto_check: 'Buscar actualizaciones automáticamente', s_auto_dl: 'Descargar actualizaciones verificadas en segundo plano',
      s_cfg_file: 'Archivo de configuración', s_open_folder: 'Abrir carpeta', s_reset: 'Restablecer configuración',
      s_reset_btn: 'Restablecer', s_reset_confirm: '¿Confirmar?',
      toast_settings_reset: 'Configuración restablecida.', toast_up_to_date: 'ProcRay está actualizado.'
    },
    zh: {
      run_as_admin: '管理员运行 ↑', admin: '管理员', standard_user: '标准用户',
      privacy_btn: '隐私', pause: '暂停',
      kpi_cpu: 'CPU 负载', kpi_ram: '物理内存', kpi_procs: '进程数',
      kpi_ports: '监听端口', kpi_ports_sub: '点击打开端口雷达 →',
      logical_cores: '{n} 逻辑核心', all_responsive: '所有窗口响应正常',
      apps_frozen: '{n} 个应用无响应', frozen_badge: '{n} 无响应',
      tab_processes: '进程', tab_locks: '文件解锁', tab_ports: '端口雷达',
      tab_mcp: 'AI / MCP', tab_settings: '设置',
      search_ph: '筛选进程、PID、端口或路径...', search_settings_ph: '筛选设置项...',
      col_process: '进程', col_pid: 'PID', col_cpu: 'CPU %', col_ram: '专用内存', col_io: '磁盘 I/O', col_status: '状态',
      col_proto: '协议', col_local: '本地端点', col_remote: '远程', col_state: '状态', col_proc_pid: '进程 / PID', col_action: '操作',
      lock_title: '哪个进程锁定了此文件或文件夹？', pick_file: '选择文件', pick_folder: '选择文件夹', scan_locks: '扫描锁定',
      reveal: '打开位置', unlock_end: '解锁并结束', free_port: '释放端口',
      ports_listen: '监听中', ports_estab: '已建立', ports_all: '全部套接字', refresh_ports: '刷新端口',
      open_loc: '打开所在目录', end_proc: '结束进程', confirm_q: '确认?',
      s_nav_title: '偏好设置', s_nav_general: '常规与启动', s_nav_appearance: '外观与语言',
      s_nav_monitoring: '监控性能', s_nav_safety: '安全与隐私', s_nav_updates: '软件更新', s_nav_about: '数据与关于',
      s_autostart: '随 Windows 开机自动启动', s_start_min: '启动时最小化到系统托盘',
      s_close_tray: '关闭窗口时最小化到托盘 (✕)', s_min_tray: '最小化时直接隐藏到托盘 (_)',
      s_show_tray: '始终显示系统托盘图标', s_topmost: '窗口始终置顶',
      s_remember_bounds: '记住窗口大小和位置',
      s_theme: '颜色主题', opt_auto: '跟随系统', opt_dark: '深色', opt_light: '浅色', opt_lang_auto: '自动 (跟随系统)',
      s_lang: '界面语言', s_compact: '紧凑表格行距', s_icons: '显示原生 .exe 图标',
      s_poll: '刷新间隔', s_pause_min: '最小化或托盘时暂停轮询', s_max_procs: '最多显示进程数',
      s_def_tab: '默认启动页面', s_def_sort: '默认进程排序',
      s_confirm_kill: '结束进程前需要二次点击确认', s_privacy: '隐私模式 (隐藏路径中的用户名)', s_priv_level: '权限级别',
      upd_idle: '准备检查', upd_checking: '检查中...', upd_up_to_date: '已是最新版',
      upd_available: '有新版本 v{ver}', upd_downloading: '正在下载...', upd_ready: '准备安装',
      upd_check_btn: '检查更新', upd_dl_btn: '下载并安装', upd_apply_btn: '重启并应用更新',
      s_auto_check: '自动检查更新', s_auto_dl: '后台自动下载并校验更新',
      s_cfg_file: '配置文件', s_open_folder: '打开目录', s_reset: '重置所有设置',
      s_reset_btn: '恢复默认', s_reset_confirm: '确认重置?',
      toast_settings_reset: '已恢复默认设置。', toast_up_to_date: 'ProcRay 已是最新版本。'
    }
  });
)JS";

    static constexpr const char* kI18nJsHw = R"JS(
  Object.assign(I18N.en, {
    tab_hardware: 'Hardware', kpi_gpu: 'GPU', kpi_disk: 'Disks', kpi_net: 'Network',
    kpi_battery: 'Power & Uptime', search_hw_ph: 'Filter GPU, SSD, HDD, or adapter...',
    hw_sum_disks: '{n} Drives', hw_sum_net: '{n} Net',
    mcp_tools_hdr: '7 Built-In MCP Tools (Zero External Deps)',
    mcp_t7: 'Live GPUs (load, VRAM, temp/power), SSD/NVMe/HDD drives, network & power.',
    hw_title: 'Hardware Telemetry', hw_customize_btn: 'Customize Widgets ⚙',
    hw_sec_cpu: 'Processor & Memory', hw_sec_gpu: 'Graphics (GPU)',
    hw_sec_disks: 'Storage — SSD, NVMe & HDD', hw_sec_net: 'Network & Power',
    hw_uptime: 'Uptime', hw_clock: 'Clock', hw_commit: 'Commit / Pagefile',
    hw_vram: 'Dedicated VRAM', hw_shared_vram: 'Shared GPU RAM', hw_temp: 'Temp',
    hw_power: 'Power', hw_fan: 'Fan', hw_active: 'Active', hw_read: 'Read', hw_write: 'Write',
    hw_capacity: 'Capacity', hw_free: 'free', hw_dl: 'Download', hw_ul: 'Upload',
    hw_total_rx: 'Total ↓', hw_total_tx: 'Total ↑', hw_link: 'Link',
    hw_ac_power: 'AC Power', hw_charging: 'Charging', hw_on_battery: 'On Battery',
    hw_disabled: 'Disabled in Settings → Hardware & Widgets.',
    hw_none_gpu: 'No hardware GPU adapter detected.',
    hw_none_disk: 'No fixed storage drives detected.',
    hw_none_net: 'No active physical network adapters.',
    hw_no_match: 'No hardware devices match this filter.',
    s_nav_widgets: 'Hardware & Widgets',
    s_widgets_sub: 'Choose visible dashboard cards & hardware sensors',
    w_cpu: 'CPU Card', w_cpu_sub: 'Load %, clock & cores',
    w_ram: 'RAM Card', w_ram_sub: 'Physical memory usage',
    w_gpu: 'GPU Card', w_gpu_sub: 'Load %, VRAM & temp',
    w_disk: 'SSD / HDD Card', w_disk_sub: 'Active % & R/W speed',
    w_net: 'Network Card', w_net_sub: 'Live download & upload',
    w_procs: 'Processes Card', w_procs_sub: 'Total count & freezes',
    w_ports: 'Listening Ports Card', w_ports_sub: 'Open sockets shortcut',
    w_battery: 'Power & Uptime Card', w_battery_sub: 'Battery % / AC & uptime',
    s_hw_gpu: 'Monitor GPUs (DXGI / PDH / NVML)',
    s_hw_gpu_desc: 'Collect live GPU utilization, VRAM usage, and discrete/integrated adapter metrics.',
    s_hw_disks: 'Monitor SSD, NVMe & HDD drives',
    s_hw_disks_desc: 'Track per-drive active %, Read/Write speed, media type, and partition free space.',
    s_hw_net: 'Monitor active network adapters',
    s_hw_net_desc: 'Track live Ethernet and Wi-Fi throughput via GetIfTable2.',
    s_hw_sensors: 'Read temperatures, power & clocks',
    s_hw_sensors_desc: 'Show GPU °C / W / Fan / MHz (NVML) and NVMe/SATA drive temperature where supported.'
  });
  Object.assign(I18N.ru, {
    tab_hardware: 'Железо', kpi_gpu: 'Видеокарта', kpi_disk: 'Диски', kpi_net: 'Сеть',
    kpi_battery: 'Питание и аптайм', search_hw_ph: 'Поиск GPU, SSD, HDD или сетевого адаптера...',
    hw_sum_disks: 'Дисков: {n}', hw_sum_net: 'Сеть: {n}',
    mcp_tools_hdr: '7 встроенных MCP-инструментов (без зависимостей)',
    mcp_t7: 'Телеметрия железа: видеокарты (загрузка, VRAM, °C/Вт), SSD/NVMe/HDD, сеть и питание.',
    hw_title: 'Аппаратный мониторинг', hw_customize_btn: 'Настроить виджеты ⚙',
    hw_sec_cpu: 'Процессор и память', hw_sec_gpu: 'Видеокарты (GPU)',
    hw_sec_disks: 'Накопители — SSD, NVMe и HDD', hw_sec_net: 'Сеть и питание',
    hw_uptime: 'Аптайм', hw_clock: 'Частота', hw_commit: 'Файл подкачки / Commit',
    hw_vram: 'Видеопамять (VRAM)', hw_shared_vram: 'Общая память GPU', hw_temp: 'Температура',
    hw_power: 'Питание', hw_fan: 'Кулер', hw_active: 'Активность', hw_read: 'Чтение', hw_write: 'Запись',
    hw_capacity: 'Занято', hw_free: 'свободно', hw_dl: 'Скачивание', hw_ul: 'Отдача',
    hw_total_rx: 'Всего ↓', hw_total_tx: 'Всего ↑', hw_link: 'Канал',
    hw_ac_power: 'От сети (AC)', hw_charging: 'Заряжается', hw_on_battery: 'От батареи',
    hw_disabled: 'Отключено в Настройках → Железо и виджеты.',
    hw_none_gpu: 'Аппаратная видеокарта не обнаружена.',
    hw_none_disk: 'Физические накопители не найдены.',
    hw_none_net: 'Нет активных физических сетевых адаптеров.',
    hw_no_match: 'По этому фильтру устройства не найдены.',
    s_nav_widgets: 'Железо и виджеты',
    s_widgets_sub: 'Настройка карточек верхней панели и датчиков железа',
    w_cpu: 'Карточка ЦП', w_cpu_sub: 'Загрузка %, частота и ядра',
    w_ram: 'Карточка ОЗУ', w_ram_sub: 'Использование памяти',
    w_gpu: 'Карточка GPU', w_gpu_sub: 'Загрузка %, VRAM и °C',
    w_disk: 'Карточка SSD / HDD', w_disk_sub: 'Активность % и R/W',
    w_net: 'Карточка Сети', w_net_sub: 'Скорость ↓ / ↑ в реальном времени',
    w_procs: 'Карточка Процессов', w_procs_sub: 'Счётчик и зависания',
    w_ports: 'Карточка Портов', w_ports_sub: 'Быстрый переход к сокетам',
    w_battery: 'Питание и аптайм', w_battery_sub: 'Батарея / AC и время работы',
    s_hw_gpu: 'Мониторинг видеокарт (DXGI / PDH / NVML)',
    s_hw_gpu_desc: 'Собирает загрузку GPU, объём занятой VRAM и данные дискретных/встроенных видеокарт.',
    s_hw_disks: 'Мониторинг накопителей SSD, NVMe и HDD',
    s_hw_disks_desc: 'Показывает активность %, скорость чтения/записи, тип диска и свободное место на разделах.',
    s_hw_net: 'Мониторинг активных сетевых адаптеров',
    s_hw_net_desc: 'Отслеживает реальную скорость Ethernet и Wi-Fi через Win32 GetIfTable2.',
    s_hw_sensors: 'Считывать температуры, мощность и частоты',
    s_hw_sensors_desc: 'Показывает °C / Вт / кулер / МГц видеокарты (NVML) и температуру NVMe/SATA дисков.'
  });
  Object.assign(I18N.uk, { tab_hardware: 'Залізо', kpi_gpu: 'Відеокарта', kpi_disk: 'Диски (SSD / HDD)', kpi_net: 'Мережа', kpi_battery: 'Живлення', s_nav_widgets: 'Залізо та віджети', hw_title: 'Апаратний моніторинг', hw_customize_btn: 'Налаштувати віджети ⚙' });
  Object.assign(I18N.de, { tab_hardware: 'Hardware', kpi_gpu: 'GPU', kpi_disk: 'Laufwerke (SSD / HDD)', kpi_net: 'Netzwerk', kpi_battery: 'Energie & Laufzeit', s_nav_widgets: 'Hardware & Widgets', hw_title: 'Hardware-Telemetrie', hw_customize_btn: 'Widgets anpassen ⚙' });
  Object.assign(I18N.es, { tab_hardware: 'Hardware', kpi_gpu: 'GPU', kpi_disk: 'Discos (SSD / HDD)', kpi_net: 'Red', kpi_battery: 'Energía y tiempo', s_nav_widgets: 'Hardware y widgets', hw_title: 'Telemetría de hardware', hw_customize_btn: 'Personalizar widgets ⚙' });
  Object.assign(I18N.zh, { tab_hardware: '硬件', kpi_gpu: '显卡 GPU', kpi_disk: '硬盘 (SSD / HDD)', kpi_net: '网络', kpi_battery: '电源与运行时间', s_nav_widgets: '硬件与小组件', hw_title: '硬件监控', hw_customize_btn: '自定义卡片 ⚙' });
)JS";

    static constexpr const char* kI18nJsUpd = R"JS(
  Object.assign(I18N.en, {
    kpi_gpu_temp: 'GPU Temp', kpi_disk_temp: 'Disk Temp',
    w_gpu_temp: 'GPU Temperature', w_gpu_temp_sub: 'Dedicated °C, power & fan card',
    w_disk_temp: 'Disk Temperature', w_disk_temp_sub: 'Hottest NVMe / SATA drive °C',
    s_notify_updates: 'Show update notifications',
    s_notify_updates_desc: 'Displays a notification card inside ProcRay and a Windows tray alert when running in background.',
    upd_notice_title_avail: 'Update v{ver} available',
    upd_notice_title_ready: 'Update v{ver} ready to install',
    upd_notice_title_dl: 'Downloading update v{ver}...',
    upd_notice_meta: 'v{cur} → v{ver} · {size}',
    upd_notice_ready_meta: 'v{ver} downloaded & SHA-256 verified',
    upd_notice_details: "What's New", upd_notice_later: 'Later',
    upd_notes_lang: 'Language: {lang}', upd_notes_show_orig: 'Show original', upd_notes_show_loc: 'Show translated',
    toast_update_ready: 'Update v{ver} is ready to install!',
    upd_err_invalid_url: 'Invalid update URL format.',
    upd_err_non_https: 'Refused non-HTTPS update URL.',
    upd_err_untrusted_host: 'Refused untrusted update host.',
    upd_err_winhttp_init: 'Failed to initialize WinHTTP session.',
    upd_err_connect_failed: 'Failed to connect to GitHub.',
    upd_err_request_failed: 'Failed to create HTTPS request.',
    upd_err_offline_timeout: 'Unable to reach GitHub (offline or connection timed out).',
    upd_err_network_failed: 'Network request failed while contacting GitHub.',
    upd_err_response_read_failed: 'Failed while reading HTTPS response.',
    upd_err_response_too_large: 'Response payload exceeded safety limit.',
    upd_err_http_error: 'GitHub returned an unexpected HTTP error.',
    upd_err_file_create_failed: 'Unable to create temporary update file.',
    upd_err_download_interrupted: 'Connection interrupted during download.',
    upd_err_download_too_large: 'Update binary exceeds maximum allowed size.',
    upd_err_disk_write_failed: 'Disk write failed while saving update.',
    upd_err_download_incomplete: 'Downloaded file is incomplete.',
    upd_err_rate_limit: 'GitHub API rate limit reached. Try again later.',
    upd_err_no_releases: 'No published GitHub releases found yet.',
    upd_err_parse_json: 'Failed to parse GitHub release JSON.',
    upd_err_missing_tag: 'Release metadata missing version tag.',
    upd_err_no_exe_asset: 'Release does not contain a procray.exe asset.',
    upd_err_checksum_dl_failed: 'Failed to download SHA256SUMS.txt for verification.',
    upd_err_checksum_invalid: 'SHA256SUMS.txt did not contain a valid hash.',
    upd_err_invalid_pe: 'Downloaded file is not a valid Windows executable.',
    upd_err_hash_failed: 'SHA-256 hash computation failed.',
    upd_err_hash_mismatch: 'SHA-256 mismatch! Update aborted for safety.',
    upd_err_finalize_failed: 'Failed to finalize staged update binary.',
    upd_err_staged_missing: 'Staged update not found. Please download again.',
    upd_err_self_path_failed: 'Unable to resolve current executable path.',
    upd_err_relaunch_failed: 'Update installed, but failed to relaunch automatically.',
    upd_err_uac_required: 'Administrator permission is required to update in this folder.',
    upd_err_replace_failed: 'Failed to replace procray.exe.',
    upd_err_no_metadata: 'No update metadata loaded. Check for updates first.',
    toast_upd_no_staged: 'No downloaded update is ready to install.'
  });
  Object.assign(I18N.ru, {
    kpi_gpu_temp: 'Темп. GPU', kpi_disk_temp: 'Темп. дисков',
    w_gpu_temp: 'Температура GPU', w_gpu_temp_sub: 'Отдельная карточка °C, Вт и кулера',
    w_disk_temp: 'Температура дисков', w_disk_temp_sub: 'Самый горячий NVMe / SATA диск',
    s_notify_updates: 'Показывать уведомления об обновлениях',
    s_notify_updates_desc: 'Показывает карточку уведомления внутри ProcRay и уведомление Windows в трее.',
    upd_notice_title_avail: 'Доступно обновление v{ver}',
    upd_notice_title_ready: 'Обновление v{ver} готово к установке',
    upd_notice_title_dl: 'Скачивание обновления v{ver}...',
    upd_notice_meta: 'v{cur} → v{ver} · {size}',
    upd_notice_ready_meta: 'v{ver} скачано и проверено по SHA-256',
    upd_notice_details: 'Что нового', upd_notice_later: 'Позже',
    upd_notes_lang: 'Язык: {lang}', upd_notes_show_orig: 'Оригинал', upd_notes_show_loc: 'Перевод',
    toast_update_ready: 'Обновление v{ver} готово к установке!',
    upd_err_invalid_url: 'Некорректный URL обновления.',
    upd_err_non_https: 'Отклонён небезопасный URL (не HTTPS).',
    upd_err_untrusted_host: 'Отклонён недоверенный домен обновления.',
    upd_err_winhttp_init: 'Не удалось инициализировать WinHTTP.',
    upd_err_connect_failed: 'Не удалось подключиться к GitHub.',
    upd_err_request_failed: 'Не удалось создать HTTPS-запрос.',
    upd_err_offline_timeout: 'Не удалось связаться с GitHub (нет сети или таймаут).',
    upd_err_network_failed: 'Ошибка сети при обращении к GitHub.',
    upd_err_response_read_failed: 'Ошибка чтения HTTPS-ответа.',
    upd_err_response_too_large: 'Ответ сервера превысил лимит безопасности.',
    upd_err_http_error: 'GitHub вернул ошибку HTTP.',
    upd_err_file_create_failed: 'Не удалось создать временный файл обновления.',
    upd_err_download_interrupted: 'Соединение прервалось во время загрузки.',
    upd_err_download_too_large: 'Размер файла обновления превышает лимит.',
    upd_err_disk_write_failed: 'Ошибка записи файла обновления на диск.',
    upd_err_download_incomplete: 'Загруженный файл неполный.',
    upd_err_rate_limit: 'Превышен лимит запросов GitHub API. Попробуйте позже.',
    upd_err_no_releases: 'Опубликованные релизы на GitHub пока не найдены.',
    upd_err_parse_json: 'Не удалось разобрать JSON ответа GitHub.',
    upd_err_missing_tag: 'В метаданных релиза отсутствует версия.',
    upd_err_no_exe_asset: 'В релизе нет файла procray.exe.',
    upd_err_checksum_dl_failed: 'Не удалось скачать SHA256SUMS.txt для проверки.',
    upd_err_checksum_invalid: 'SHA256SUMS.txt не содержит корректный хэш.',
    upd_err_invalid_pe: 'Загруженный файл не является корректным EXE.',
    upd_err_hash_failed: 'Не удалось вычислить контрольную сумму SHA-256.',
    upd_err_hash_mismatch: 'SHA-256 не совпал! Обновление отменено в целях безопасности.',
    upd_err_finalize_failed: 'Не удалось сохранить проверенный файл обновления.',
    upd_err_staged_missing: 'Скачанный файл обновления не найден. Скачайте заново.',
    upd_err_self_path_failed: 'Не удалось определить путь к текущему procray.exe.',
    upd_err_relaunch_failed: 'Обновление установлено, но не удалось перезапуститься автоматически.',
    upd_err_uac_required: 'Для обновления в этой папке требуются права администратора.',
    upd_err_replace_failed: 'Не удалось заменить procray.exe.',
    upd_err_no_metadata: 'Данные об обновлении не загружены. Сначала проверьте обновления.',
    toast_upd_no_staged: 'Нет скачанного обновления для установки.'
  });
)JS";

    static constexpr const char* kI18nJsUpd2 = R"JS(
  Object.assign(I18N.uk, {
    kpi_gpu_temp: 'Темп. GPU', kpi_disk_temp: 'Темп. дисків',
    w_gpu_temp: 'Температура GPU', w_gpu_temp_sub: 'Окрема картка °C, Вт та кулера',
    w_disk_temp: 'Температура дисків', w_disk_temp_sub: 'Найгарячіший NVMe / SATA диск',
    s_updates_sub: 'GitHub Releases із перевіркою SHA-256',
    s_auto_check_desc: 'Перевіряє релізи під час запуску та кожні 12 годин.',
    s_auto_dl_desc: 'Завантажує та перевіряє SHA-256 у фоні; перезапуск за вашим кліком.',
    s_notify_updates: 'Показувати сповіщення про оновлення',
    s_notify_updates_desc: 'Картка всередині ProcRay та сповіщення Windows у треї.',
    upd_error: 'Помилка перевірки', upd_release_notes: 'Зміни ↗',
    upd_desc_idle: 'Перевіряє офіційні релізи ring3labs/procray по HTTPS та звіряє SHA256SUMS.txt.',
    upd_desc_checking: 'Запит до GitHub Releases API...',
    upd_desc_latest: 'У вас остання версія (v{ver}).',
    upd_desc_avail: 'Доступна версія v{ver} ({size}). Перевірка SHA-256 перед встановленням.',
    upd_desc_ready: 'ProcRay v{ver} завантажено та перевірено. Натисніть «Перезапустити та застосувати».',
    upd_sha_ok: 'SHA-256 підтверджено: {hash}', upd_sha_unverified: 'SHA-256: {hash}',
    upd_notice_title_avail: 'Доступне оновлення v{ver}',
    upd_notice_title_ready: 'Оновлення v{ver} готове',
    upd_notice_title_dl: 'Завантаження v{ver}...',
    upd_notice_meta: 'v{cur} → v{ver} · {size}',
    upd_notice_ready_meta: 'v{ver} перевірено за SHA-256',
    upd_notice_details: 'Що нового', upd_notice_later: 'Пізніше',
    upd_notes_lang: 'Мова: {lang}', upd_notes_show_orig: 'Оригінал', upd_notes_show_loc: 'Переклад',
    toast_update_found: 'Доступне оновлення v{ver}!', toast_update_ready: 'Оновлення v{ver} готове!',
    upd_err_offline_timeout: 'Немає звʼязку з GitHub (офлайн або таймаут).',
    upd_err_rate_limit: 'Ліміт запитів GitHub API. Спробуйте пізніше.',
    upd_err_hash_mismatch: 'SHA-256 не збігається! Оновлення скасовано.',
    upd_err_uac_required: 'Потрібні права адміністратора для цієї теки.',
    toast_upd_no_staged: 'Немає завантаженого оновлення.'
  });
  Object.assign(I18N.de, {
    kpi_gpu_temp: 'GPU-Temp.', kpi_disk_temp: 'Laufwerk-Temp.',
    w_gpu_temp: 'GPU-Temperatur', w_gpu_temp_sub: 'Eigene °C-, Watt- & Lüfter-Karte',
    w_disk_temp: 'Laufwerkstemperatur', w_disk_temp_sub: 'Wärmstes NVMe-/SATA-Laufwerk',
    s_updates_sub: 'GitHub Releases mit SHA-256-Prüfung',
    s_auto_check_desc: 'Prüft beim Start und alle 12 Stunden auf neue Releases.',
    s_auto_dl_desc: 'Lädt und prüft SHA-256 im Hintergrund; Neustart erst per Klick.',
    s_notify_updates: 'Update-Benachrichtigungen anzeigen',
    s_notify_updates_desc: 'Zeigt eine Benachrichtigungskarte in ProcRay und eine Tray-Meldung.',
    upd_error: 'Prüfung fehlgeschlagen', upd_release_notes: 'Änderungen ↗',
    upd_desc_idle: 'Prüft offizielle ring3labs/procray-Releases per HTTPS und SHA256SUMS.txt.',
    upd_desc_checking: 'Kontaktiere GitHub Releases API...',
    upd_desc_latest: 'Sie verwenden die neueste Version (v{ver}).',
    upd_desc_avail: 'ProcRay v{ver} verfügbar ({size}). Vor Installation per SHA-256 geprüft.',
    upd_desc_ready: 'ProcRay v{ver} ist bereit. Klicken Sie auf „Neu starten & Anwenden“.',
    upd_sha_ok: 'SHA-256 bestätigt: {hash}', upd_sha_unverified: 'SHA-256: {hash}',
    upd_notice_title_avail: 'Update v{ver} verfügbar',
    upd_notice_title_ready: 'Update v{ver} bereit',
    upd_notice_title_dl: 'Update v{ver} wird geladen...',
    upd_notice_meta: 'v{cur} → v{ver} · {size}',
    upd_notice_ready_meta: 'v{ver} per SHA-256 geprüft',
    upd_notice_details: 'Neuigkeiten', upd_notice_later: 'Später',
    upd_notes_lang: 'Sprache: {lang}', upd_notes_show_orig: 'Original', upd_notes_show_loc: 'Übersetzung',
    toast_update_found: 'Update v{ver} verfügbar!', toast_update_ready: 'Update v{ver} bereit!',
    upd_err_offline_timeout: 'GitHub nicht erreichbar (offline oder Timeout).',
    upd_err_rate_limit: 'GitHub-API-Limit erreicht. Bitte später erneut versuchen.',
    upd_err_hash_mismatch: 'SHA-256 stimmt nicht überein! Abgebrochen.',
    upd_err_uac_required: 'Administratorrechte für diesen Ordner erforderlich.',
    toast_upd_no_staged: 'Kein heruntergeladenes Update vorhanden.'
  });
  Object.assign(I18N.es, {
    kpi_gpu_temp: 'Temp. GPU', kpi_disk_temp: 'Temp. disco',
    w_gpu_temp: 'Temperatura GPU', w_gpu_temp_sub: 'Tarjeta dedicada de °C, W y ventilador',
    w_disk_temp: 'Temperatura de discos', w_disk_temp_sub: 'Unidad NVMe / SATA más caliente',
    s_updates_sub: 'GitHub Releases con verificación SHA-256',
    s_auto_check_desc: 'Comprueba al iniciar y cada 12 horas en GitHub Releases.',
    s_auto_dl_desc: 'Descarga y verifica SHA-256 en segundo plano; reinicia al hacer clic.',
    s_notify_updates: 'Mostrar notificaciones de actualización',
    s_notify_updates_desc: 'Muestra una tarjeta en ProcRay y un aviso de Windows en la bandeja.',
    upd_error: 'Error al comprobar', upd_release_notes: 'Notas ↗',
    upd_desc_idle: 'Comprueba lanzamientos oficiales ring3labs/procray por HTTPS y SHA256SUMS.txt.',
    upd_desc_checking: 'Consultando GitHub Releases API...',
    upd_desc_latest: 'Tienes la última versión (v{ver}).',
    upd_desc_avail: 'ProcRay v{ver} disponible ({size}). Se verifica con SHA-256 antes de instalar.',
    upd_desc_ready: 'ProcRay v{ver} descargado y verificado. Haz clic en «Reiniciar y aplicar».',
    upd_sha_ok: 'SHA-256 verificado: {hash}', upd_sha_unverified: 'SHA-256: {hash}',
    upd_notice_title_avail: 'Actualización v{ver} disponible',
    upd_notice_title_ready: 'Actualización v{ver} lista',
    upd_notice_title_dl: 'Descargando v{ver}...',
    upd_notice_meta: 'v{cur} → v{ver} · {size}',
    upd_notice_ready_meta: 'v{ver} verificada con SHA-256',
    upd_notice_details: 'Novedades', upd_notice_later: 'Más tarde',
    upd_notes_lang: 'Idioma: {lang}', upd_notes_show_orig: 'Original', upd_notes_show_loc: 'Traducción',
    toast_update_found: '¡Actualización v{ver} disponible!', toast_update_ready: '¡Actualización v{ver} lista!',
    upd_err_offline_timeout: 'No se pudo conectar con GitHub (sin conexión o tiempo agotado).',
    upd_err_rate_limit: 'Límite de GitHub API alcanzado. Inténtalo más tarde.',
    upd_err_hash_mismatch: '¡SHA-256 no coincide! Actualización cancelada.',
    upd_err_uac_required: 'Se requieren permisos de administrador para esta carpeta.',
    toast_upd_no_staged: 'No hay actualización lista para instalar.'
  });
  Object.assign(I18N.zh, {
    kpi_gpu_temp: 'GPU 温度', kpi_disk_temp: '硬盘温度',
    w_gpu_temp: 'GPU 温度卡片', w_gpu_temp_sub: '独立显示 °C、功耗和风扇转速',
    w_disk_temp: '硬盘温度卡片', w_disk_temp_sub: '最高温度的 NVMe / SATA 硬盘',
    s_updates_sub: 'GitHub Releases + SHA-256 校验',
    s_auto_check_desc: '启动时及每 12 小时自动检查 GitHub Releases。',
    s_auto_dl_desc: '后台下载并校验 SHA-256，点击后才会重启替换。',
    s_notify_updates: '显示更新通知',
    s_notify_updates_desc: '在 ProcRay 内显示通知卡片，后台运行时显示 Windows 托盘提示。',
    upd_error: '检查失败', upd_release_notes: '更新日志 ↗',
    upd_desc_idle: '通过 HTTPS 检查 ring3labs/procray 官方发布，并在替换前校验 SHA256SUMS.txt。',
    upd_desc_checking: '正在连接 GitHub Releases API...',
    upd_desc_latest: '当前已是最新版本 (v{ver})。',
    upd_desc_avail: '发现新版本 v{ver} ({size})，安装前将进行 SHA-256 校验。',
    upd_desc_ready: 'ProcRay v{ver} 已校验完成，点击“重启并应用更新”。',
    upd_sha_ok: 'SHA-256 已通过: {hash}', upd_sha_unverified: 'SHA-256: {hash}',
    upd_notice_title_avail: '发现新版本 v{ver}',
    upd_notice_title_ready: '更新 v{ver} 已就绪',
    upd_notice_title_dl: '正在下载 v{ver}...',
    upd_notice_meta: 'v{cur} → v{ver} · {size}',
    upd_notice_ready_meta: 'v{ver} 已通过 SHA-256 校验',
    upd_notice_details: '更新内容', upd_notice_later: '稍后',
    upd_notes_lang: '语言: {lang}', upd_notes_show_orig: '原文', upd_notes_show_loc: '译文',
    toast_update_found: '发现新版本 v{ver}！', toast_update_ready: '更新 v{ver} 已就绪！',
    upd_err_offline_timeout: '无法连接 GitHub（离线或超时）。',
    upd_err_rate_limit: 'GitHub API 速率受限，请稍后再试。',
    upd_err_hash_mismatch: 'SHA-256 校验失败！已中止更新。',
    upd_err_uac_required: '此目录需要管理员权限才能更新。',
    toast_upd_no_staged: '没有已下载的更新可供安装。'
  });
)JS";

    static constexpr const char* kI18nJsTray = R"JS(
  Object.assign(I18N.en, {
    kpi_cpu_temp: 'CPU Temp', w_cpu_temp: 'CPU Temperature',
    w_cpu_temp_sub: 'Hybrid Ring 3 (HWiNFO / CoreTemp / LHM / ACPI)',
    cpu_temp_acpi_tip: 'ACPI Thermal Zone (may be static on desktops). Run HWiNFO (Shared Memory), Core Temp, or LibreHardwareMonitor for real CPU Package °C.',
    cpu_temp_none: 'No Ring 3 source (HWiNFO / CoreTemp / LHM)',
    s_tray_mode: 'System tray icon mode',
    s_tray_mode_desc: 'Display a live bar or numeric metric directly in the taskbar tray (dynamic GDI, taskbar-theme aware).',
    s_tray_tip: 'Live metrics in tray tooltip',
    s_tray_tip_desc: 'Show CPU %, RAM %, GPU °C and Disk °C when hovering over the tray icon.',
    tray_opt_logo: 'ProcRay Logo', tray_opt_bar: 'CPU Load Bar',
    tray_opt_cpu_pct: 'CPU Load (%)', tray_opt_ram_pct: 'RAM Usage (%)',
    tray_opt_gpu_temp: 'GPU Temp (°C)', tray_opt_cpu_temp: 'CPU Temp (°C)'
  });
  Object.assign(I18N.ru, {
    kpi_cpu_temp: 'Темп. CPU', w_cpu_temp: 'Температура CPU',
    w_cpu_temp_sub: 'Гибрид Ring 3 (HWiNFO / CoreTemp / LHM / ACPI)',
    cpu_temp_acpi_tip: 'Зона ACPI (на десктопах бывает заглушкой BIOS). Для реальной °C процессора запустите HWiNFO (Shared Memory), Core Temp или LibreHardwareMonitor.',
    cpu_temp_none: 'Нет источника Ring 3 (HWiNFO / CoreTemp / LHM)',
    s_tray_mode: 'Режим иконки в трее',
    s_tray_mode_desc: 'Показывает живую шкалу или цифры прямо в системном трее (динамический GDI под тему панели задач).',
    s_tray_tip: 'Живая сводка при наведении на трей',
    s_tray_tip_desc: 'Показывать ЦП %, ОЗУ %, GPU °C и диски °C в подсказке иконки трея.',
    tray_opt_logo: 'Логотип ProcRay', tray_opt_bar: 'Шкала загрузки ЦП',
    tray_opt_cpu_pct: 'Загрузка ЦП (%)', tray_opt_ram_pct: 'Загрузка ОЗУ (%)',
    tray_opt_gpu_temp: 'Температура GPU (°C)', tray_opt_cpu_temp: 'Температура CPU (°C)'
  });
  Object.assign(I18N.uk, {
    kpi_cpu_temp: 'Темп. CPU', w_cpu_temp: 'Температура CPU',
    s_tray_mode: 'Режим іконки в треї', s_tray_tip: 'Жива зводка у підказці трею',
    tray_opt_logo: 'Логотип ProcRay', tray_opt_bar: 'Шкала завантаження ЦП',
    tray_opt_cpu_pct: 'Завантаження ЦП (%)', tray_opt_ram_pct: 'Завантаження ОЗП (%)',
    tray_opt_gpu_temp: 'Температура GPU (°C)', tray_opt_cpu_temp: 'Температура CPU (°C)'
  });
  Object.assign(I18N.de, {
    kpi_cpu_temp: 'CPU-Temp.', w_cpu_temp: 'CPU-Temperatur',
    s_tray_mode: 'Tray-Symbol-Modus', s_tray_tip: 'Live-Werte im Tray-Tooltip',
    tray_opt_logo: 'ProcRay-Logo', tray_opt_bar: 'CPU-Balken',
    tray_opt_cpu_pct: 'CPU-Last (%)', tray_opt_ram_pct: 'RAM-Auslastung (%)',
    tray_opt_gpu_temp: 'GPU-Temp. (°C)', tray_opt_cpu_temp: 'CPU-Temp. (°C)'
  });
  Object.assign(I18N.es, {
    kpi_cpu_temp: 'Temp. CPU', w_cpu_temp: 'Temperatura CPU',
    s_tray_mode: 'Modo de icono en bandeja', s_tray_tip: 'Métricas en vivo al pasar el cursor',
    tray_opt_logo: 'Logo de ProcRay', tray_opt_bar: 'Barra de CPU',
    tray_opt_cpu_pct: 'Carga de CPU (%)', tray_opt_ram_pct: 'Uso de RAM (%)',
    tray_opt_gpu_temp: 'Temp. GPU (°C)', tray_opt_cpu_temp: 'Temp. CPU (°C)'
  });
  Object.assign(I18N.zh, {
    kpi_cpu_temp: 'CPU 温度', w_cpu_temp: 'CPU 温度卡片',
    s_tray_mode: '托盘图标显示模式', s_tray_tip: '托盘悬停显示实时摘要',
    tray_opt_logo: 'ProcRay 图标', tray_opt_bar: 'CPU 负载条',
    tray_opt_cpu_pct: 'CPU 负载 (%)', tray_opt_ram_pct: '内存占用 (%)',
    tray_opt_gpu_temp: 'GPU 温度 (°C)', tray_opt_cpu_temp: 'CPU 温度 (°C)'
  });
)JS";

    static constexpr const char* kScriptJs1 = R"JS(
  const send = (obj) => window.chrome?.webview?.postMessage(obj);
  const $ = (id) => document.getElementById(id);
  const esc = (s) => String(s ?? '').replace(/[&<>"']/g, (c) => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[c]));

  const LANG_NAMES = { en: 'English', ru: 'Русский', uk: 'Українська', de: 'Deutsch', es: 'Español', zh: '简体中文' };

  const state = {
    version: '1.5.0',
    tab: 'processes',
    sortBy: 'cpu',
    filter: '',
    portFilter: 'listen',
    pollMs: 2000,
    minimized: false,
    maximized: false,
    nativeNcDrag: true,
    privacy: false,
    isElevated: false,
    selectedPid: null,
    exePath: 'procray.exe',
    icons: Object.create(null),
    armedPid: null,
    armedTimer: null,
    resetArmed: false,
    resetTimer: null,
    cpuHist: [],
    cpuTempHist: [],
    ramHist: [],
    gpuHist: [],
    gpuTempHist: [],
    diskHist: [],
    diskTempHist: [],
    netHist: [],
    dismissedUpdateVer: '',
    showOriginalNotes: false,
    lastSnap: null,
    lastHw: null,
    lastListeningPorts: null,
    lastLocks: null,
    lastInspect: null,
    allPorts: [],
    timer: null,
    lang: 'en',
    theme: 'dark',
    settings: {
      autostart: false,
      start_minimized: false,
      close_to_tray: true,
      minimize_to_tray: false,
      show_tray_icon: true,
      tray_icon_mode: 'logo',
      tray_live_tooltip: true,
      always_on_top: false,
      remember_window_bounds: true,
      theme: 'auto',
      effective_theme: 'dark',
      system_theme: 'dark',
      language: 'auto',
      effective_language: 'en',
      system_language: 'en',
      compact_rows: false,
      show_process_icons: true,
      poll_ms: 2000,
      pause_when_minimized: true,
      max_processes: 160,
      default_tab: 'processes',
      default_sort: 'cpu',
      kpi_cpu: true,
      kpi_cpu_temp: false,
      kpi_ram: true,
      kpi_gpu: true,
      kpi_gpu_temp: false,
      kpi_disk: true,
      kpi_disk_temp: false,
      kpi_net: false,
      kpi_procs: true,
      kpi_ports: true,
      kpi_battery: false,
      hw_gpu: true,
      hw_disks: true,
      hw_network: true,
      hw_sensors: true,
      confirm_kill: true,
      privacy_mode: false,
      auto_check_updates: true,
      auto_download_updates: false,
      notify_updates: true,
      autostart_disabled_by_windows: false,
      settings_path: ''
    },
    update: {
      status: 'idle',
      latest_version: '',
      release_url: 'https://github.com/ring3labs/procray/releases',
      release_notes: '',
      asset_size: 0,
      downloaded: 0,
      total: 0,
      sha256_verified: false,
      actual_sha256: '',
      error_code: '',
      error: ''
    }
  };

  function t(key, vars) {
    const dict = I18N[state.lang] || I18N.en;
    let str = (dict && dict[key]) || I18N.en[key] || key;
    if (vars) {
      for (const [k, v] of Object.entries(vars)) {
        str = str.replaceAll('{' + k + '}', String(v));
      }
    }
    return str;
  }

  function cssVar(name) {
    return getComputedStyle(document.documentElement).getPropertyValue(name).trim();
  }

  function maskPath(p) {
    if (!p) return '';
    if (!state.privacy) return p;
    return String(p).replace(/^([A-Za-z]:\\Users\\)([^\\]+)/i, '$1dev');
  }

  function iconHtml(exePath) {
    if (!state.settings.show_process_icons) return '';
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
    toastTimer = setTimeout(() => el.classList.remove('show'), 2800);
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
    svg.innerHTML = `<polygon points="${area}" fill="${stroke}" fill-opacity="0.12"/>` +
      `<polyline points="${pts.join(' ')}" fill="none" stroke="${stroke}" stroke-width="1.75" stroke-linejoin="round" stroke-linecap="round"/>`;
  }

  function updateMcpConfig() {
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

  function updateSearchPlaceholder() {
    if (state.tab === 'settings') $('globalSearch').placeholder = t('search_settings_ph');
    else if (state.tab === 'hardware') $('globalSearch').placeholder = t('search_hw_ph');
    else $('globalSearch').placeholder = t('search_ph');
  }

  function renderWinControls() {
    $('btnWinMin').title = t('win_min');
    $('btnWinMax').title = state.maximized ? t('win_restore') : t('win_max');
    $('btnWinClose').title = state.settings.close_to_tray ? t('win_close_tray') : t('win_close');
    $('icoWinMax').innerHTML = state.maximized
      ? '<path d="M3.2 1.5h4.3a1 1 0 0 1 1 1v4.3" stroke="currentColor" stroke-width="1.1" fill="none"/><rect x="1.5" y="3.2" width="5.3" height="5.3" rx="0.8" stroke="currentColor" stroke-width="1.1" fill="none"/>'
      : '<rect x="1.5" y="1.5" width="7" height="7" rx="1" stroke="currentColor" stroke-width="1.1" fill="none"/>';
  }

  function applyTranslations() {
    document.documentElement.lang = state.lang;
    document.querySelectorAll('[data-i18n]').forEach(el => {
      const key = el.dataset.i18n;
      if (key) el.textContent = t(key);
    });
    $('btnPrivacy').title = t('privacy_title');
    $('lockPathInput').placeholder = t('lock_ph');
    updateSearchPlaceholder();
    renderWinControls();
    renderPrivilegeControls();
    renderSettingsDynamicDescriptions();
    renderUpdateUi();
    if (state.lastSnap) renderSnapshot(state.lastSnap, state.lastListeningPorts, false, state.lastHw);
    if (state.tab === 'ports' || state.allPorts.length) renderPorts();
    if (state.lastLocks) renderLocks(state.lastLocks);
    if (state.lastInspect && $('drawer').classList.contains('open')) renderDrawer(state.lastInspect);
  }

  function renderPrivilegeControls() {
    $('privBadge').textContent = state.isElevated ? t('admin') : t('run_as_admin');
    $('privBadge').classList.toggle('admin', state.isElevated);
    $('privBadge').classList.toggle('elevate-btn', !state.isElevated);
    $('privBadge').title = state.isElevated ? t('elevated_title') : t('elevate_title');

    const pill = $('settingsPrivPill');
    const btn = $('btnSettingsElevate');
    pill.textContent = state.isElevated ? t('admin') : t('standard_user');
    pill.className = 'pill ' + (state.isElevated ? 'ok' : 'muted');
    btn.style.display = state.isElevated ? 'none' : 'inline-flex';
  }

  function renderSettingsDynamicDescriptions() {
    const s = state.settings;
    const sysThemeLbl = s.system_theme === 'light' ? t('opt_light') : t('opt_dark');
    const curThemeLbl = s.theme === 'light' ? t('opt_light') : t('opt_dark');
    $('themeDesc').textContent = s.theme === 'auto'
      ? t('s_theme_desc_auto', { sys: sysThemeLbl })
      : t('s_theme_desc_fixed', { mode: curThemeLbl });

    const sysLangName = LANG_NAMES[s.system_language] || 'English';
    $('langDesc').textContent = s.language === 'auto'
      ? t('s_lang_desc_auto', { sys: sysLangName })
      : t('s_lang_desc_fixed');

    $('settingsPathText').textContent = maskPath(s.settings_path || 'settings.json');
    $('autostartWarnBadge').style.display = s.autostart_disabled_by_windows ? 'inline-flex' : 'none';
  }

  function applySettingsState(s, isInitial = false) {
    if (!s || typeof s !== 'object') return;
    state.settings = Object.assign({}, state.settings, s);
    state.theme = state.settings.effective_theme || 'dark';
    state.lang = state.settings.effective_language || 'en';
    state.privacy = !!state.settings.privacy_mode;
    state.pollMs = Number(state.settings.poll_ms ?? 2000);

    document.documentElement.setAttribute('data-theme', state.theme);
    document.body.classList.toggle('compact', !!state.settings.compact_rows);
    $('btnPrivacy').classList.toggle('primary', state.privacy);

    // Sync topbar cadence buttons
    document.querySelectorAll('#topCadence button').forEach(b => {
      b.classList.toggle('active', Number(b.dataset.ms) === state.pollMs);
    });

    // Sync Settings toggles, selects, and segmented controls
    document.querySelectorAll('#view-settings input[type="checkbox"][data-setting]').forEach(inp => {
      inp.checked = !!state.settings[inp.dataset.setting];
    });
    document.querySelectorAll('#view-settings select[data-setting]').forEach(sel => {
      const v = String(state.settings[sel.dataset.setting] ?? '');
      if (sel.value !== v) sel.value = v;
    });
    document.querySelectorAll('#view-settings .seg[data-seg]').forEach(seg => {
      const v = String(state.settings[seg.dataset.seg] ?? '');
      seg.querySelectorAll('button').forEach(b => b.classList.toggle('active', b.dataset.val === v));
    });

    if (isInitial) {
      state.sortBy = state.settings.default_sort || 'cpu';
      document.querySelectorAll('#view-processes thead th').forEach(th => {
        th.classList.toggle('sorted', th.dataset.sort === state.sortBy);
      });
    }

    applyTranslations();
    applyKpiVisibility();
    renderSpark('sparkCpu', state.cpuHist, cssVar('--spark-cpu') || '#FAFAFA');
    renderSpark('sparkRam', state.ramHist, cssVar('--spark-ram') || '#38BDF8');
    renderSpark('sparkGpu', state.gpuHist, cssVar('--spark-gpu') || '#A855F7');
    renderSpark('sparkDisk', state.diskHist, cssVar('--spark-disk') || '#F59E0B');
    renderSpark('sparkNet', state.netHist, cssVar('--spark-net') || '#10B981');
    if (state.lastHw) renderHardwareTab();
    resetTimer();
  }

  function patchSettings(patch) {
    send({ action: 'update_settings', patch });
  }
)JS";

    static constexpr const char* kScriptJs2 = R"JS(
  function shouldPausePolling() {
    return !!state.settings.pause_when_minimized && (state.minimized || document.hidden);
  }

  function requestSnapshot() {
    if (shouldPausePolling()) return;
    send({
      action: 'snapshot',
      tab: state.tab,
      filter: state.tab === 'processes' ? state.filter : '',
      sort_by: state.sortBy,
      limit: state.settings.max_processes || 160
    });
  }

  function requestPorts() {
    send({ action: 'ports', listening_only: state.portFilter === 'listen' });
  }

  function resetTimer() {
    clearInterval(state.timer);
    state.timer = null;
    if (state.pollMs > 0) {
      state.timer = setInterval(() => {
        if (shouldPausePolling()) return;
        if (state.tab === 'ports') requestPorts();
        else requestSnapshot();
      }, state.pollMs);
    }
  }

  function filterSettingsRows() {
    const q = state.tab === 'settings' ? state.filter.trim().toLowerCase() : '';
    document.querySelectorAll('#view-settings .s-section').forEach(sec => {
      const rows = sec.querySelectorAll('.s-row, .upd-banner, .about-box');
      if (!q) {
        sec.classList.remove('hidden-by-filter');
        rows.forEach(r => r.classList.remove('hidden-by-filter'));
        return;
      }
      let anyVisible = false;
      rows.forEach(r => {
        const match = r.textContent.toLowerCase().includes(q);
        r.classList.toggle('hidden-by-filter', !match);
        if (match) anyVisible = true;
      });
      sec.classList.toggle('hidden-by-filter', !anyVisible);
    });
  }

  function switchTab(tab, scrollTarget) {
    state.tab = tab;
    document.querySelectorAll('.tab').forEach(b => b.classList.toggle('active', b.dataset.tab === tab));
    document.querySelectorAll('.view').forEach(v => v.classList.toggle('active', v.id === 'view-' + tab));
    updateSearchPlaceholder();
    if (tab === 'processes' || tab === 'hardware') requestSnapshot();
    if (tab === 'hardware' && state.lastHw) renderHardwareTab();
    if (tab === 'ports') requestPorts();
    if (tab === 'mcp') updateMcpConfig();
    if (tab === 'settings') {
      $('drawer').classList.remove('open');
      filterSettingsRows();
      if (scrollTarget) {
        const el = $(scrollTarget);
        if (el) el.scrollIntoView({ behavior: 'smooth', block: 'start' });
        document.querySelectorAll('.snav-item').forEach(n => n.classList.toggle('active', n.dataset.sec === scrollTarget));
      }
    }
    renderUpdateUi();
  }

  function renderSnapshot(snap, listeningPorts, recordHist = true, hw = null) {
    state.lastSnap = snap;
    if (hw && typeof hw === 'object') state.lastHw = hw;
    if (typeof listeningPorts === 'number') state.lastListeningPorts = listeningPorts;

    const cpu = Number(snap.total_cpu_percent || 0);
    const ram = Number(snap.ram_percent || 0);
    $('kpiCpu').textContent = cpu.toFixed(1) + '%';
    const clkMhz = state.lastHw?.cpu_clock_mhz || 0;
    const clkTxt = clkMhz > 0 ? ` · ${(clkMhz / 1000).toFixed(1)} GHz` : '';
    $('kpiCores').textContent = t('logical_cores', { n: snap.logical_cores || 1 }) + clkTxt;
    $('kpiRam').textContent = ram.toFixed(1) + '%';
    $('kpiRamSub').textContent = `${(snap.used_ram_bytes / 1073741824).toFixed(1)}/${(snap.total_ram_bytes / 1073741824).toFixed(0)} GB`;
    $('kpiProcs').textContent = String(snap.process_count || 0);
    $('tabProcCount').textContent = String(snap.process_count || 0);
    if (typeof state.lastListeningPorts === 'number') {
      $('kpiPorts').textContent = String(state.lastListeningPorts);
      $('tabPortCount').textContent = String(state.lastListeningPorts);
    }

    const hung = snap.hung_count || 0;
    $('hungBadge').style.display = hung > 0 ? 'inline-flex' : 'none';
    $('hungBadge').textContent = t('frozen_badge', { n: hung });
    $('kpiHungSub').textContent = hung > 0 ? t('apps_frozen', { n: hung }) : t('all_responsive');
    $('kpiHungSub').style.color = hung > 0 ? 'var(--danger)' : 'var(--text-3)';

    if (recordHist) {
      state.cpuHist.push(cpu); if (state.cpuHist.length > 40) state.cpuHist.shift();
      state.ramHist.push(ram); if (state.ramHist.length > 40) state.ramHist.shift();
    }
    renderSpark('sparkCpu', state.cpuHist, cssVar('--spark-cpu') || '#FAFAFA');
    renderSpark('sparkRam', state.ramHist, cssVar('--spark-ram') || '#38BDF8');

    renderHardwareKpis(recordHist);
    if (state.tab === 'hardware') renderHardwareTab();

    const rows = (snap.processes || []).map(p => {
      const cpuCls = p.cpu_percent >= 25 ? 'high' : (p.cpu_percent >= 8 ? 'med' : '');
      const ramPct = snap.total_ram_bytes > 0 ? Math.min(100, (p.private_bytes / snap.total_ram_bytes) * 100 * 4) : 0;
      const sel = p.pid === state.selectedPid ? ' class="selected"' : '';
      const status = p.is_hung
        ? `<span class="pill frozen">${esc(t('status_frozen'))}</span>`
        : (p.is_critical ? `<span class="pill muted">${esc(t('status_system'))}</span>`
                         : `<span class="pill ok">${esc(t('status_ok'))}</span>`);
      return `<tr data-pid="${p.pid}"${sel}>
        <td><div class="proc-cell">${iconHtml(p.exe_path)}<div class="proc-meta"><div class="proc-name">${esc(p.name)}</div><div class="proc-path">${esc(maskPath(p.exe_path) || t('protected_sys'))}</div></div></div></td>
        <td class="num" style="color:var(--text-2)">${p.pid}</td>
        <td class="num"><div class="bar-cell"><span>${Number(p.cpu_percent).toFixed(1)}%</span><div class="mini-bar"><div class="mini-fill ${cpuCls}" style="width:${Math.min(100, p.cpu_percent)}%"></div></div></div></td>
        <td class="num"><div class="bar-cell"><span>${fmtBytes(p.private_bytes)}</span><div class="mini-bar"><div class="mini-fill ram" style="width:${ramPct.toFixed(0)}%"></div></div></div></td>
        <td class="num" style="color:var(--text-2)">${p.io_bytes_per_sec > 0 ? fmtBytes(p.io_bytes_per_sec) + '/s' : '—'}</td>
        <td>${status}</td>
      </tr>`;
    });
    $('procBody').innerHTML = rows.join('');
  }

  function renderPorts() {
    const q = state.tab === 'ports' ? state.filter.trim().toLowerCase() : '';
    const list = state.allPorts.filter(e => {
      if (state.portFilter === 'listen' && e.state !== 'LISTEN' && e.state !== 'UDP') return false;
      if (state.portFilter === 'estab' && e.state !== 'ESTABLISHED') return false;
      if (!q) return true;
      return String(e.local_port).includes(q) || String(e.remote_port).includes(q) ||
        String(e.pid).includes(q) || (e.process_name || '').toLowerCase().includes(q) ||
        (e.local_addr || '').toLowerCase().includes(q);
    });
    if (!list.length) {
      $('portBody').innerHTML = `<tr><td colspan="6" style="text-align:center;color:var(--text-3);padding:28px">${esc(t('no_ports'))}</td></tr>`;
      return;
    }
    const freeLbl = esc(t('free_port'));
    $('portBody').innerHTML = list.slice(0, 300).map(e => {
      const stCls = e.state === 'LISTEN' ? 'ok' : (e.state === 'ESTABLISHED' ? 'estab' : 'muted');
      const rem = e.remote_port ? `${esc(e.remote_addr)}:${e.remote_port}` : '*';
      return `<tr data-pid="${e.pid}">
        <td><span class="pill muted">${esc(e.protocol)}</span></td>
        <td style="font-family:var(--mono)"><span style="color:var(--text-3)">${esc(e.local_addr)}:</span><strong style="color:var(--text)">${e.local_port}</strong></td>
        <td style="font-family:var(--mono);color:var(--text-2)">${rem}</td>
        <td><span class="pill ${stCls}">${esc(e.state)}</span></td>
        <td><div class="proc-cell">${iconHtml(e.exe_path)}<div class="proc-meta"><span class="proc-name">${esc(e.process_name)}</span> <span style="font-family:var(--mono);color:var(--text-3);font-size:11px">#${e.pid}</span></div></div></td>
        <td class="num"><button class="btn sm danger btn-kill" data-kill-pid="${e.pid}" data-orig="${freeLbl}" ${e.is_critical ? 'disabled' : ''}>${freeLbl}</button></td>
      </tr>`;
    }).join('');
  }

  function renderLocks(res) {
    state.lastLocks = res;
    if (!res.ok) {
      $('lockSummary').textContent = '';
      $('lockResults').innerHTML = `<div class="empty-box" style="color:var(--danger-text)">${esc(res.error || 'Scan failed.')}</div>`;
      return;
    }
    const holders = res.holders || [];
    const trunc = res.scan_truncated ? t('lock_trunc') : '';
    $('lockSummary').textContent = t('lock_summary', {
      files: res.files_scanned,
      trunc,
      path: maskPath(res.target_path),
      count: holders.length
    });
    if (!holders.length) {
      $('lockResults').innerHTML = `<div class="empty-box" style="color:var(--emerald)">${esc(t('lock_none'))}</div>`;
      return;
    }
    const revLbl = esc(t('reveal'));
    const unlLbl = esc(t('unlock_end'));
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
          ${h.exe_path ? `<button class="btn sm btn-reveal" data-path="${esc(h.exe_path)}">${revLbl}</button>` : ''}
          <button class="btn sm danger btn-kill" data-kill-pid="${h.pid}" data-orig="${unlLbl}" ${h.is_critical ? 'disabled' : ''}>${unlLbl}</button>
        </div>
      </div>`).join('');
  }

  function renderDrawer(d) {
    state.lastInspect = d;
    if (!d.found) {
      $('drawer').classList.remove('open');
      showToast(t('toast_proc_exited'), true);
      return;
    }
    $('drawer').classList.add('open');
    $('dName').textContent = d.name;
    $('dPid').textContent = `PID ${d.pid} · PPID ${d.parent_pid} · ${t('threads_lbl', { n: d.threads })}`;
    const ports = d.ports || [];
    const mods = d.modules || [];
    const endLbl = esc(t('end_proc'));
    $('drawerBody').innerHTML = `
      <div class="d-actions">
        ${d.exe_path ? `<button class="btn sm btn-reveal" data-path="${esc(d.exe_path)}">${esc(t('open_loc'))}</button>` : ''}
        <button class="btn sm danger btn-kill" data-kill-pid="${d.pid}" data-orig="${endLbl}" ${d.is_critical ? 'disabled' : ''}>${d.is_critical ? esc(t('sys_protected')) : endLbl}</button>
      </div>
      <div class="d-path">${esc(maskPath(d.exe_path) || t('protected_sys'))}</div>
      <div class="d-grid">
        <div class="d-card"><div class="d-label">${esc(t('col_ram'))}</div><div class="d-val">${fmtBytes(d.private_bytes)}</div></div>
        <div class="d-card"><div class="d-label">${esc(t('working_set'))}</div><div class="d-val">${fmtBytes(d.working_set_bytes)}</div></div>
        <div class="d-card"><div class="d-label">${esc(t('disk_read'))}</div><div class="d-val">${fmtBytes(d.io_read_bytes)}</div></div>
        <div class="d-card"><div class="d-label">${esc(t('disk_write'))}</div><div class="d-val">${fmtBytes(d.io_write_bytes)}</div></div>
      </div>
      <div>
        <div class="sec-title">${esc(t('open_ports', { n: ports.length }))}</div>
        <div class="mod-list">${ports.length ? ports.map(p => `<div class="mod-item">${esc(p.protocol)} ${esc(p.local_addr)}:${p.local_port} · ${esc(p.state)}</div>`).join('') : `<div class="mod-item" style="color:var(--text-3)">${esc(t('no_sockets'))}</div>`}</div>
      </div>
      <div>
        <div class="sec-title">${esc(t('loaded_dlls', { n: mods.length, denied: d.modules_access_denied ? t('admin_for_full') : '' }))}</div>
        <div class="mod-list">${mods.length ? mods.map(m => `<div class="mod-item" title="${esc(maskPath(m))}">${esc(maskPath(m))}</div>`).join('') : `<div class="mod-item" style="color:var(--text-3)">${esc(t('unavailable'))}</div>`}</div>
      </div>`;
  }
)JS";

    static constexpr const char* kScriptJsHw = R"JS(
  function fmtRate(bps) {
    if (!bps || bps <= 0) return '0 B/s';
    if (bps >= 1073741824) return (bps / 1073741824).toFixed(2) + ' GB/s';
    if (bps >= 1048576) return (bps / 1048576).toFixed(1) + ' MB/s';
    if (bps >= 1024) return (bps / 1024).toFixed(0) + ' KB/s';
    return bps + ' B/s';
  }

  function fmtLinkSpeed(bps) {
    if (!bps || bps <= 0) return '—';
    if (bps >= 1000000000) return (bps / 1000000000).toFixed(bps % 1000000000 === 0 ? 0 : 1) + ' Gbps';
    if (bps >= 1000000) return Math.round(bps / 1000000) + ' Mbps';
    return Math.round(bps / 1000) + ' Kbps';
  }

  function fmtUptime(sec) {
    sec = Math.max(0, Math.floor(sec || 0));
    const d = Math.floor(sec / 86400);
    const h = Math.floor((sec % 86400) / 3600);
    const m = Math.floor((sec % 3600) / 60);
    if (d > 0) return `${d}d ${String(h).padStart(2, '0')}h ${String(m).padStart(2, '0')}m`;
    return `${h}h ${String(m).padStart(2, '0')}m`;
  }

  function tempTier(c) {
    if (c >= 82) return 'hot';
    if (c >= 68) return 'warm';
    return 'cool';
  }

  function applyKpiVisibility() {
    const s = state.settings;
    const map = {
      cpu: !!s.kpi_cpu,
      cpu_temp: !!s.kpi_cpu_temp,
      ram: !!s.kpi_ram,
      gpu: !!s.kpi_gpu && !!s.hw_gpu,
      gpu_temp: !!s.kpi_gpu_temp && !!s.hw_gpu,
      disk: !!s.kpi_disk && !!s.hw_disks,
      disk_temp: !!s.kpi_disk_temp && !!s.hw_disks,
      net: !!s.kpi_net && !!s.hw_network,
      procs: !!s.kpi_procs,
      ports: !!s.kpi_ports,
      battery: !!s.kpi_battery
    };
    let visible = 0;
    document.querySelectorAll('#kpiStrip .kpi[data-kpi]').forEach(el => {
      const show = !!map[el.dataset.kpi];
      el.classList.toggle('hidden-kpi', !show);
      if (show) visible++;
    });
    const strip = $('kpiStrip');
    strip.classList.toggle('empty', visible === 0);
    strip.classList.toggle('dense', visible >= 5);
    const cols = visible === 0 ? 1 : (visible <= 6 ? visible : (visible <= 8 ? 4 : 5));
    strip.style.setProperty('--kpi-cols', String(cols));
  }

  function renderHardwareKpis(recordHist = true) {
    const hw = state.lastHw;
    if (!hw) return;
    if (typeof renderCpuTempKpis === 'function') renderCpuTempKpis(hw, recordHist);

    const gpus = hw.gpus || [];
    const disks = hw.disks || [];
    const nets = hw.net_adapters || [];
    const totalHw = gpus.length + disks.length;
    $('tabHwCount').textContent = totalHw > 0 ? String(totalHw) : '';

    // GPU KPI + Prominent Inline Temp Pill + Standalone Temp Card
    const gpuTempPill = $('kpiGpuTemp');
    if (gpus.length) {
      const g = gpus[0];
      const u = Number(g.utilization_percent || 0);
      $('kpiGpu').textContent = u.toFixed(0) + '%';
      const vramPart = g.vram_total_bytes > 0
        ? `${(g.vram_used_bytes / 1073741824).toFixed(1)}/${(g.vram_total_bytes / 1073741824).toFixed(0)} GB`
        : g.name;
      $('kpiGpuSub').textContent = vramPart;
      $('kpiGpuSub').title = g.name;
      if (state.settings.hw_sensors && g.has_temp) {
        const tier = tempTier(g.temp_c);
        gpuTempPill.textContent = `${g.temp_c}°C`;
        gpuTempPill.className = `kpi-temp ${tier}`;
        gpuTempPill.style.display = 'inline-flex';
      } else {
        gpuTempPill.style.display = 'none';
      }
      if (recordHist) { state.gpuHist.push(u); if (state.gpuHist.length > 40) state.gpuHist.shift(); }

      if (g.has_temp) {
        const tier = tempTier(g.temp_c);
        const col = tier === 'hot' ? (cssVar('--danger') || '#FF4D00') : (tier === 'warm' ? (cssVar('--amber') || '#F59E0B') : (cssVar('--emerald') || '#10B981'));
        $('kpiGpuTempVal').textContent = `${g.temp_c}°C`;
        $('kpiGpuTempVal').style.color = col;
        const extras = [];
        if (g.has_power) extras.push(`${Number(g.power_watts).toFixed(0)} W`);
        if (g.has_fan) extras.push(`${t('hw_fan')} ${g.fan_percent}%`);
        $('kpiGpuTempSub').textContent = extras.length ? extras.join(' · ') : g.name;
        if (recordHist) { state.gpuTempHist.push(g.temp_c); if (state.gpuTempHist.length > 40) state.gpuTempHist.shift(); }
        renderSpark('sparkGpuTemp', state.gpuTempHist, col);
      } else {
        $('kpiGpuTempVal').textContent = '—';
        $('kpiGpuTempVal').style.color = '';
        $('kpiGpuTempSub').textContent = g.name;
        renderSpark('sparkGpuTemp', [], cssVar('--emerald') || '#10B981');
      }
    } else {
      $('kpiGpu').textContent = '—';
      $('kpiGpuSub').textContent = state.settings.hw_gpu ? t('hw_none_gpu') : t('hw_disabled');
      gpuTempPill.style.display = 'none';
      $('kpiGpuTempVal').textContent = '—';
      $('kpiGpuTempVal').style.color = '';
      $('kpiGpuTempSub').textContent = state.settings.hw_gpu ? t('hw_none_gpu') : t('hw_disabled');
    }
    renderSpark('sparkGpu', state.gpuHist, cssVar('--spark-gpu') || '#A855F7');

    // Disks KPI + Inline Max Temp Pill + Standalone Disk Temp Card
    const diskTempPill = $('kpiDiskTemp');
    let hottestDisk = null;
    for (const d of disks) {
      if (d.has_temp && (!hottestDisk || d.temp_c > hottestDisk.temp_c)) hottestDisk = d;
    }
    if (disks.length) {
      const act = Number(hw.max_disk_active_percent || 0);
      $('kpiDisk').textContent = act.toFixed(0) + '%';
      const rw = (hw.total_disk_read_bps || 0) + (hw.total_disk_write_bps || 0);
      if (rw > 4096) {
        $('kpiDiskSub').textContent = `R ${fmtRate(hw.total_disk_read_bps)} · W ${fmtRate(hw.total_disk_write_bps)}`;
      } else {
        const parts = [];
        if (hw.ssd_count > 0) parts.push(`${hw.ssd_count} SSD`);
        if (hw.hdd_count > 0) parts.push(`${hw.hdd_count} HDD`);
        $('kpiDiskSub').textContent = parts.length ? parts.join(' · ') : `${disks.length} drive(s)`;
      }
      if (state.settings.hw_sensors && hottestDisk) {
        const dTier = hottestDisk.temp_c >= 65 ? 'hot' : (hottestDisk.temp_c >= 52 ? 'warm' : 'cool');
        diskTempPill.textContent = `${hottestDisk.temp_c}°C`;
        diskTempPill.className = `kpi-temp ${dTier}`;
        diskTempPill.style.display = 'inline-flex';
      } else {
        diskTempPill.style.display = 'none';
      }
      if (recordHist) { state.diskHist.push(act); if (state.diskHist.length > 40) state.diskHist.shift(); }

      if (hottestDisk) {
        const dTier = hottestDisk.temp_c >= 65 ? 'hot' : (hottestDisk.temp_c >= 52 ? 'warm' : 'cool');
        const col = dTier === 'hot' ? (cssVar('--danger') || '#FF4D00') : (dTier === 'warm' ? (cssVar('--amber') || '#F59E0B') : (cssVar('--amber') || '#F59E0B'));
        $('kpiDiskTempVal').textContent = `${hottestDisk.temp_c}°C`;
        $('kpiDiskTempVal').style.color = dTier === 'cool' ? '' : col;
        $('kpiDiskTempSub').textContent = `${hottestDisk.model}${hottestDisk.letters ? ' · ' + hottestDisk.letters : ''}`;
        if (recordHist) { state.diskTempHist.push(hottestDisk.temp_c); if (state.diskTempHist.length > 40) state.diskTempHist.shift(); }
        renderSpark('sparkDiskTemp', state.diskTempHist, col);
      } else {
        $('kpiDiskTempVal').textContent = '—';
        $('kpiDiskTempVal').style.color = '';
        $('kpiDiskTempSub').textContent = t('unavailable');
        renderSpark('sparkDiskTemp', [], cssVar('--amber') || '#F59E0B');
      }
    } else {
      $('kpiDisk').textContent = '—';
      $('kpiDiskSub').textContent = state.settings.hw_disks ? t('hw_none_disk') : t('hw_disabled');
      diskTempPill.style.display = 'none';
      $('kpiDiskTempVal').textContent = '—';
      $('kpiDiskTempVal').style.color = '';
      $('kpiDiskTempSub').textContent = state.settings.hw_disks ? t('hw_none_disk') : t('hw_disabled');
    }
    renderSpark('sparkDisk', state.diskHist, cssVar('--spark-disk') || '#F59E0B');

    // Network KPI
    const rx = Number(hw.total_net_rx_bps || 0);
    const tx = Number(hw.total_net_tx_bps || 0);
    $('kpiNet').textContent = `↓ ${fmtRate(rx)}`;
    $('kpiNetSub').textContent = nets.length
      ? `↑ ${fmtRate(tx)} · ${nets[0].name}`
      : (state.settings.hw_network ? t('hw_none_net') : t('hw_disabled'));
    if (recordHist) {
      const netPct = Math.min(100, Math.log10(1 + (rx + tx) / 1024) * 20);
      state.netHist.push(netPct); if (state.netHist.length > 40) state.netHist.shift();
    }
    renderSpark('sparkNet', state.netHist, cssVar('--spark-net') || '#10B981');

    // Power & Uptime KPI
    const pwr = hw.power || {};
    if (pwr.has_battery) {
      $('kpiBattery').textContent = `${pwr.percent}%`;
      $('kpiBatterySub').textContent = `${pwr.charging ? t('hw_charging') : t('hw_on_battery')} · ${fmtUptime(hw.uptime_seconds)}`;
    } else {
      $('kpiBattery').textContent = fmtUptime(hw.uptime_seconds);
      $('kpiBatterySub').textContent = t('hw_ac_power');
    }
  }

  function renderHardwareTab() {
    const hw = state.lastHw;
    const snap = state.lastSnap;
    const root = $('hwContent');
    if (!hw || !snap) {
      root.innerHTML = '<div class="empty-box">Loading hardware telemetry...</div>';
      return;
    }

    const q = state.tab === 'hardware' ? state.filter.trim().toLowerCase() : '';
    const matches = (text) => !q || String(text || '').toLowerCase().includes(q);
    const gpus = hw.gpus || [];
    const disks = hw.disks || [];
    const nets = hw.net_adapters || [];
    const pwr = hw.power || {};

    $('hwSummaryLine').textContent = `${hw.cpu_name || 'CPU'} · ${gpus.length} GPU · ${t('hw_sum_disks', { n: disks.length })} · ${t('hw_sum_net', { n: nets.length })} · ${t('hw_uptime')} ${fmtUptime(hw.uptime_seconds)}`;

    const html = [];

    // 1. CPU & Memory section
    const cpuMatch = matches(hw.cpu_name + ' cpu processor ram memory commit');
    if (cpuMatch) {
      const cpuPct = Number(snap.total_cpu_percent || 0);
      const ramPct = Number(snap.ram_percent || 0);
      const commitPct = hw.commit_limit_bytes > 0 ? Math.min(100, (hw.commit_used_bytes / hw.commit_limit_bytes) * 100) : 0;
      const clkStr = hw.cpu_clock_mhz > 0 ? `${(hw.cpu_clock_mhz / 1000).toFixed(2)} GHz` : '—';
      const maxClkStr = hw.cpu_max_clock_mhz > 0 ? ` / ${(hw.cpu_max_clock_mhz / 1000).toFixed(2)} GHz` : '';
      const cpuTempBadge = (state.settings.hw_sensors && hw.has_cpu_temp)
        ? `<span class="pill ${hw.cpu_temp_source === 'ACPI' ? 'muted' : (hw.cpu_temp_c >= 82 ? 'frozen' : (hw.cpu_temp_c >= 68 ? 'warn' : 'ok'))}" title="${esc(hw.cpu_temp_source === 'ACPI' ? t('cpu_temp_acpi_tip') : hw.cpu_temp_source)}">${hw.cpu_temp_c}°C${hw.cpu_temp_source === 'ACPI' ? ' · ACPI' : (hw.cpu_temp_source ? ' · ' + esc(hw.cpu_temp_source) : '')}</span>`
        : '';
      html.push(`<div class="hw-sec">
        <div class="sec-title">${esc(t('hw_sec_cpu'))}</div>
        <div class="hw-grid-2">
          <div class="hw-card">
            <div class="hw-card-hdr">
              <div>
                <div class="hw-badges"><span class="pill muted">CPU</span><span class="pill ok">${esc(t('logical_cores', { n: snap.logical_cores || 1 }))}</span>${cpuTempBadge}</div>
                <div class="hw-card-name">${esc(hw.cpu_name || 'CPU')}</div>
              </div>
              <div class="hw-big">${cpuPct.toFixed(1)}%</div>
            </div>
            <div class="hw-bar"><div class="hw-fill ${cpuPct >= 85 ? 'high' : ''}" style="width:${Math.min(100, cpuPct).toFixed(1)}%"></div></div>
            <div class="hw-stats">
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_clock'))}</div><div class="hw-stat-v">${esc(clkStr + maxClkStr)}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_uptime'))}</div><div class="hw-stat-v">${esc(fmtUptime(hw.uptime_seconds))}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('kpi_procs'))}</div><div class="hw-stat-v">${snap.process_count || 0}</div></div>
            </div>
          </div>
          <div class="hw-card">
            <div class="hw-card-hdr">
              <div>
                <div class="hw-badges"><span class="pill estab">RAM</span><span class="pill ${pwr.has_battery ? (pwr.charging ? 'ok' : 'warn') : 'muted'}">${pwr.has_battery ? `${pwr.percent}% ${esc(pwr.charging ? t('hw_charging') : t('hw_on_battery'))}` : esc(t('hw_ac_power'))}</span></div>
                <div class="hw-card-name">${esc(t('kpi_ram'))}</div>
              </div>
              <div class="hw-big">${ramPct.toFixed(1)}%</div>
            </div>
            <div class="hw-bar-wrap">
              <div class="hw-bar-lbl"><span>${fmtBytes(snap.used_ram_bytes)}</span><span>${fmtBytes(snap.total_ram_bytes)}</span></div>
              <div class="hw-bar"><div class="hw-fill ${ramPct >= 90 ? 'high' : 'ram'}" style="width:${Math.min(100, ramPct).toFixed(1)}%"></div></div>
            </div>
            <div class="hw-bar-wrap">
              <div class="hw-bar-lbl"><span>${esc(t('hw_commit'))}</span><span>${fmtBytes(hw.commit_used_bytes)} / ${fmtBytes(hw.commit_limit_bytes)}</span></div>
              <div class="hw-bar"><div class="hw-fill ram" style="opacity:0.65;width:${commitPct.toFixed(1)}%"></div></div>
            </div>
          </div>
        </div>
      </div>`);
    }

    // 2. Graphics (GPUs)
)JS";

    static constexpr const char* kScriptJsHw2 = R"JS(
    const filtGpus = gpus.filter(g => matches(`${g.name} ${g.vendor} gpu graphics vram video`));
    if (!q || filtGpus.length) {
      let gpuBody = '';
      if (!state.settings.hw_gpu) {
        gpuBody = `<div class="empty-box">${esc(t('hw_disabled'))}</div>`;
      } else if (!filtGpus.length) {
        gpuBody = `<div class="empty-box">${esc(t('hw_none_gpu'))}</div>`;
      } else {
        gpuBody = `<div class="${filtGpus.length > 1 ? 'hw-grid-2' : ''}" style="display:grid;gap:12px">${filtGpus.map(g => {
          const u = Number(g.utilization_percent || 0);
          const vramPct = g.vram_total_bytes > 0 ? Math.min(100, (g.vram_used_bytes / g.vram_total_bytes) * 100) : 0;
          const tempCls = g.temp_c >= 82 ? 'frozen' : (g.temp_c >= 68 ? 'warn' : 'ok');
          const chips = [];
          if (state.settings.hw_sensors && g.has_temp) chips.push(`<span class="pill ${tempCls}">${g.temp_c}°C</span>`);
          if (state.settings.hw_sensors && g.has_power) chips.push(`<span class="pill muted">${Number(g.power_watts).toFixed(0)} W</span>`);
          if (state.settings.hw_sensors && g.has_fan) chips.push(`<span class="pill muted">${esc(t('hw_fan'))} ${g.fan_percent}%</span>`);
          if (state.settings.hw_sensors && g.has_clock) chips.push(`<span class="pill muted">${g.clock_mhz} MHz</span>`);
          return `<div class="hw-card">
            <div class="hw-card-hdr">
              <div>
                <div class="hw-badges"><span class="pill violet">${esc(g.vendor || 'GPU')}</span>${chips.join('')}</div>
                <div class="hw-card-name">${esc(g.name)}</div>
              </div>
              <div class="hw-big">${u.toFixed(0)}%</div>
            </div>
            <div class="hw-bar"><div class="hw-fill ${u >= 90 ? 'high' : 'gpu'}" style="width:${Math.min(100, u).toFixed(1)}%"></div></div>
            ${g.vram_total_bytes > 0 ? `<div class="hw-bar-wrap">
              <div class="hw-bar-lbl"><span>${esc(t('hw_vram'))}</span><span>${fmtBytes(g.vram_used_bytes)} / ${fmtBytes(g.vram_total_bytes)} (${vramPct.toFixed(0)}%)</span></div>
              <div class="hw-bar"><div class="hw-fill ${vramPct >= 92 ? 'high' : 'ram'}" style="width:${vramPct.toFixed(1)}%"></div></div>
            </div>` : ''}
            <div class="hw-stats">
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_shared_vram'))}</div><div class="hw-stat-v">${fmtBytes(g.shared_total_bytes)}</div></div>
              ${state.settings.hw_sensors && g.has_temp ? `<div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_temp'))}</div><div class="hw-stat-v">${g.temp_c} °C</div></div>` : ''}
              ${state.settings.hw_sensors && g.has_power ? `<div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_power'))}</div><div class="hw-stat-v">${Number(g.power_watts).toFixed(1)} W</div></div>` : ''}
              ${state.settings.hw_sensors && g.has_clock ? `<div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_clock'))}</div><div class="hw-stat-v">${g.clock_mhz} MHz</div></div>` : ''}
            </div>
          </div>`;
        }).join('')}</div>`;
      }
      html.push(`<div class="hw-sec"><div class="sec-title">${esc(t('hw_sec_gpu'))} (${filtGpus.length})</div>${gpuBody}</div>`);
    }

    // 3. Storage — SSD, NVMe & HDD
    const filtDisks = disks.filter(d => matches(`${d.model} ${d.media_type} ${d.bus_type} ${d.letters} ssd hdd nvme disk storage`));
    if (!q || filtDisks.length) {
      let diskBody = '';
      if (!state.settings.hw_disks) {
        diskBody = `<div class="empty-box">${esc(t('hw_disabled'))}</div>`;
      } else if (!filtDisks.length) {
        diskBody = `<div class="empty-box">${esc(t('hw_none_disk'))}</div>`;
      } else {
        diskBody = `<div class="hw-grid-disks">${filtDisks.map(d => {
          const mediaCls = d.media_type === 'NVMe' ? 'estab' : (d.media_type === 'SSD' ? 'ok' : (d.media_type === 'HDD' ? 'warn' : 'muted'));
          const act = Number(d.active_percent || 0);
          const usedPct = Number(d.used_percent || 0);
          const tempPill = (state.settings.hw_sensors && d.has_temp)
            ? `<span class="pill ${d.temp_c >= 60 ? 'warn' : 'muted'}">${d.temp_c}°C</span>` : '';
          const vols = (d.volumes || []).map(v =>
            `<span class="hw-vol-chip">${esc(v.letter)}${v.label ? ' ' + esc(v.label) : ''} · ${fmtBytes(v.free_bytes)} ${esc(t('hw_free'))}</span>`
          ).join('');
          return `<div class="hw-card">
            <div class="hw-card-hdr">
              <div>
                <div class="hw-badges">
                  <span class="pill ${mediaCls}">${esc(d.media_type)}</span>
                  ${d.bus_type && d.bus_type !== d.media_type ? `<span class="pill muted">${esc(d.bus_type)}</span>` : ''}
                  ${d.letters ? `<span class="pill muted">${esc(d.letters)}</span>` : ''}
                  ${tempPill}
                </div>
                <div class="hw-card-name">${esc(d.model)}</div>
              </div>
              <div class="hw-big">${act.toFixed(0)}%</div>
            </div>
            <div class="hw-bar-wrap">
              <div class="hw-bar-lbl"><span>${esc(t('hw_capacity'))}</span><span>${fmtBytes(d.used_bytes)} / ${fmtBytes(d.total_bytes)} (${usedPct.toFixed(0)}%)</span></div>
              <div class="hw-bar"><div class="hw-fill ${usedPct >= 90 ? 'high' : 'disk'}" style="width:${Math.min(100, usedPct).toFixed(1)}%"></div></div>
            </div>
            <div class="hw-stats">
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_read'))}</div><div class="hw-stat-v">${fmtRate(d.read_bytes_per_sec)}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_write'))}</div><div class="hw-stat-v">${fmtRate(d.write_bytes_per_sec)}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_active'))}</div><div class="hw-stat-v">${act.toFixed(1)}%</div></div>
            </div>
            ${vols ? `<div class="hw-vols">${vols}</div>` : ''}
          </div>`;
        }).join('')}</div>`;
      }
      html.push(`<div class="hw-sec"><div class="sec-title">${esc(t('hw_sec_disks'))} (${filtDisks.length})</div>${diskBody}</div>`);
    }

    // 4. Network Adapters
    const filtNets = nets.filter(n => matches(`${n.name} ${n.description} ${n.media} net network ethernet wifi`));
    if (!q || filtNets.length) {
      let netBody = '';
      if (!state.settings.hw_network) {
        netBody = `<div class="empty-box">${esc(t('hw_disabled'))}</div>`;
      } else if (!filtNets.length) {
        netBody = `<div class="empty-box">${esc(t('hw_none_net'))}</div>`;
      } else {
        netBody = `<div class="hw-grid-2">${filtNets.map(n => `
          <div class="hw-card">
            <div class="hw-card-hdr">
              <div>
                <div class="hw-badges">
                  <span class="pill ok">${esc(n.media)}</span>
                  <span class="pill muted">${esc(t('hw_link'))} ${esc(fmtLinkSpeed(n.link_speed_bps))}</span>
                </div>
                <div class="hw-card-name">${esc(n.name)}</div>
                <div class="hw-card-meta">${esc(n.description)}</div>
              </div>
            </div>
            <div class="hw-stats">
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_dl'))}</div><div class="hw-stat-v" style="color:var(--emerald)">↓ ${fmtRate(n.rx_bytes_per_sec)}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_ul'))}</div><div class="hw-stat-v" style="color:var(--cyan)">↑ ${fmtRate(n.tx_bytes_per_sec)}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_total_rx'))}</div><div class="hw-stat-v">${fmtBytes(n.total_rx_bytes)}</div></div>
              <div class="hw-stat"><div class="hw-stat-k">${esc(t('hw_total_tx'))}</div><div class="hw-stat-v">${fmtBytes(n.total_tx_bytes)}</div></div>
            </div>
          </div>`).join('')}</div>`;
      }
      html.push(`<div class="hw-sec"><div class="sec-title">${esc(t('hw_sec_net'))} (${filtNets.length})</div>${netBody}</div>`);
    }

    root.innerHTML = html.length ? html.join('') : `<div class="empty-box">${esc(t('hw_no_match'))}</div>`;
  }
)JS";

    static constexpr const char* kScriptJsCpuTemp = R"JS(
  function renderCpuTempKpis(hw, recordHist) {
    const cpuTempPill = $('kpiCpuTemp');
    const cpuTempVal = $('kpiCpuTempVal');
    const cpuTempSub = $('kpiCpuTempSub');
    if (hw.has_cpu_temp) {
      const isAcpi = hw.cpu_temp_source === 'ACPI';
      const tier = isAcpi ? 'acpi' : tempTier(hw.cpu_temp_c);
      if (state.settings.hw_sensors || state.settings.kpi_cpu_temp) {
        cpuTempPill.textContent = `${hw.cpu_temp_c}°C`;
        cpuTempPill.className = `kpi-temp ${tier}`;
        cpuTempPill.title = isAcpi ? t('cpu_temp_acpi_tip') : (hw.cpu_temp_source || 'CPU');
        cpuTempPill.style.display = 'inline-flex';
      } else {
        cpuTempPill.style.display = 'none';
      }
      const col = isAcpi ? (cssVar('--text-2') || '#A1A1AA')
        : (tier === 'hot' ? (cssVar('--danger') || '#FF4D00')
          : (tier === 'warm' ? (cssVar('--amber') || '#F59E0B') : (cssVar('--emerald') || '#10B981')));
      cpuTempVal.textContent = `${hw.cpu_temp_c}°C`;
      cpuTempVal.style.color = col;
      cpuTempSub.textContent = isAcpi ? 'ACPI (BIOS)' : (hw.cpu_temp_source || 'CPU');
      cpuTempSub.title = isAcpi ? t('cpu_temp_acpi_tip') : (hw.cpu_name || '');
      if (recordHist) { state.cpuTempHist.push(hw.cpu_temp_c); if (state.cpuTempHist.length > 40) state.cpuTempHist.shift(); }
      renderSpark('sparkCpuTemp', state.cpuTempHist, col);
    } else {
      cpuTempPill.style.display = 'none';
      cpuTempVal.textContent = '—';
      cpuTempVal.style.color = '';
      cpuTempSub.textContent = t('cpu_temp_none');
      cpuTempSub.title = t('cpu_temp_acpi_tip');
      renderSpark('sparkCpuTemp', [], cssVar('--text-3') || '#71717A');
    }
  }
)JS";

    static constexpr const char* kScriptJs3 = R"JS(
  function formatUpdateError(u) {
    if (u.error_code) {
      const key = 'upd_err_' + u.error_code;
      const dict = I18N[state.lang] || I18N.en;
      if (dict[key] || I18N.en[key]) return t(key);
    }
    return u.error || t('upd_error');
  }

  function extractLocalizedNotes(raw, lang) {
    const src = String(raw || '').trim();
    if (!src) return { text: '', hasLangBlocks: false, usedLang: lang };
    const blocks = {};
    const re = /<!--\s*lang:([a-z]{2})\s*-->([\s\S]*?)<!--\s*\/lang:\1\s*-->/gi;
    let m;
    while ((m = re.exec(src)) !== null) {
      blocks[m[1].toLowerCase()] = m[2].trim();
    }
    const keys = Object.keys(blocks);
    if (!keys.length) return { text: src, hasLangBlocks: false, usedLang: 'en' };
    if (blocks[lang]) return { text: blocks[lang], hasLangBlocks: keys.length > 1, usedLang: lang };
    if (blocks.en) return { text: blocks.en, hasLangBlocks: keys.length > 1, usedLang: 'en' };
    return { text: blocks[keys[0]], hasLangBlocks: keys.length > 1, usedLang: keys[0] };
  }

  function renderUpdateUi() {
    const u = state.update;
    $('updCurrentVer').textContent = `ProcRay v${state.version}`;
    $('aboutTitle').textContent = `ProcRay v${state.version} · ring3labs`;

    const pill = $('updStatusPill');
    const txt = $('updStatusText');
    const prog = $('updProgWrap');
    const notes = $('updNotesBox');
    const notesBar = $('updNotesBar');
    const notesLangLbl = $('updNotesLangLabel');
    const btnToggleLang = $('btnToggleNotesLang');
    const hashLine = $('updHashLine');
    const btnCheck = $('btnCheckUpdate');
    const btnDl = $('btnDownloadUpdate');
    const btnApply = $('btnApplyUpdate');
    const btnRel = $('btnOpenRelease');
    const topPill = $('updateBadge');
    const dot1 = $('settingsTabDot');
    const dot2 = $('snavUpdateDot');

    const hasNotice = (u.status === 'available' || u.status === 'ready');
    const isDl = (u.status === 'downloading');
    topPill.style.display = hasNotice ? 'inline-flex' : 'none';
    if (hasNotice) topPill.textContent = `↑ v${u.latest_version}`;
    dot1.classList.toggle('show', hasNotice);
    dot2.classList.toggle('show', hasNotice);

    const parsed = extractLocalizedNotes(u.release_notes, state.lang);
    const origParsed = extractLocalizedNotes(u.release_notes, 'en');
    const showNotes = !!parsed.text && (hasNotice || isDl);
    notes.classList.toggle('show', showNotes);
    notesBar.classList.toggle('show', showNotes && parsed.hasLangBlocks);
    if (showNotes) {
      const showingOrig = state.showOriginalNotes && parsed.usedLang !== 'en';
      const displayNotes = showingOrig ? origParsed.text : parsed.text;
      notes.textContent = displayNotes;
      const shownCode = showingOrig ? 'en' : parsed.usedLang;
      notesLangLbl.textContent = t('upd_notes_lang', { lang: LANG_NAMES[shownCode] || shownCode.toUpperCase() });
      btnToggleLang.style.display = parsed.usedLang !== 'en' ? 'inline-block' : 'none';
      btnToggleLang.textContent = showingOrig ? t('upd_notes_show_loc') : t('upd_notes_show_orig');
    }

    prog.classList.toggle('show', isDl);
    hashLine.style.display = (u.status === 'ready' && u.actual_sha256) ? 'block' : 'none';
    if (u.actual_sha256) {
      hashLine.textContent = u.sha256_verified
        ? t('upd_sha_ok', { hash: u.actual_sha256 })
        : t('upd_sha_unverified', { hash: u.actual_sha256 });
    }

    btnCheck.disabled = (u.status === 'checking' || isDl);
    btnDl.style.display = (u.status === 'available') ? 'inline-flex' : 'none';
    btnApply.style.display = (u.status === 'ready') ? 'inline-flex' : 'none';
    btnRel.style.display = (u.release_url && (hasNotice || u.status === 'up_to_date')) ? 'inline-flex' : 'none';

    const pct = u.total > 0 ? Math.min(100, Math.round((u.downloaded / u.total) * 100)) : 0;
    const bytesTxt = u.total > 0 ? `${fmtBytes(u.downloaded)} / ${fmtBytes(u.total)}` : fmtBytes(u.downloaded);

    if (u.status === 'checking') {
      pill.className = 'pill estab';
      pill.textContent = t('upd_checking');
      txt.textContent = t('upd_desc_checking');
    } else if (u.status === 'up_to_date') {
      pill.className = 'pill ok';
      pill.textContent = t('upd_up_to_date');
      txt.textContent = t('upd_desc_latest', { ver: state.version });
    } else if (u.status === 'available') {
      pill.className = 'pill estab';
      pill.textContent = t('upd_available', { ver: u.latest_version });
      txt.textContent = t('upd_desc_avail', { ver: u.latest_version, size: u.asset_size ? fmtBytes(u.asset_size) : 'EXE' });
    } else if (isDl) {
      pill.className = 'pill estab';
      pill.textContent = `${t('upd_downloading')} ${pct}%`;
      $('updProgFill').style.width = pct + '%';
      $('updProgLabel').textContent = pct + '%';
      $('updProgBytes').textContent = bytesTxt;
    } else if (u.status === 'ready') {
      pill.className = 'pill ok';
      pill.textContent = t('upd_ready');
      txt.textContent = t('upd_desc_ready', { ver: u.latest_version });
    } else if (u.status === 'error') {
      pill.className = 'pill frozen';
      pill.textContent = t('upd_error');
      txt.textContent = formatUpdateError(u);
    } else {
      pill.className = 'pill muted';
      pill.textContent = t('upd_idle');
      txt.textContent = t('upd_desc_idle');
    }

    // Persistent floating in-app notification card
    const notice = $('updNotice');
    const dismissed = (u.latest_version && state.dismissedUpdateVer === u.latest_version && u.status !== 'ready' && !isDl);
    const showNoticeCard = state.settings.notify_updates && (hasNotice || isDl) && !dismissed && state.tab !== 'settings';
    notice.classList.toggle('show', showNoticeCard);
    notice.classList.toggle('ready', u.status === 'ready');
    if (showNoticeCard) {
      const nTitle = $('updNoticeTitle');
      const nMeta = $('updNoticeMeta');
      const nSnip = $('updNoticeSnippet');
      const nProg = $('updNoticeProg');
      const nAct = $('btnUpdNoticeAct');
      nProg.classList.toggle('show', isDl);
      const cleanSnip = parsed.text
        .split(/\r?\n/)
        .map(l => l.trim())
        .filter(l => l && !/^#{1,4}\s/.test(l))
        .map(l => l.replace(/^[-*]\s+/, '• '))
        .slice(0, 3)
        .join('\n');
      nSnip.textContent = cleanSnip;
      nSnip.style.display = (cleanSnip && !isDl) ? '-webkit-box' : 'none';
      if (isDl) {
        nTitle.textContent = t('upd_notice_title_dl', { ver: u.latest_version || '' });
        nMeta.textContent = bytesTxt;
        $('updNoticeFill').style.width = pct + '%';
        $('updNoticePct').textContent = pct + '%';
        $('updNoticeBytes').textContent = bytesTxt;
        nAct.style.display = 'none';
      } else if (u.status === 'ready') {
        nTitle.textContent = t('upd_notice_title_ready', { ver: u.latest_version });
        nMeta.textContent = t('upd_notice_ready_meta', { ver: u.latest_version });
        nAct.style.display = 'inline-flex';
        nAct.textContent = t('upd_apply_btn');
      } else {
        nTitle.textContent = t('upd_notice_title_avail', { ver: u.latest_version });
        nMeta.textContent = t('upd_notice_meta', { cur: state.version, ver: u.latest_version, size: u.asset_size ? fmtBytes(u.asset_size) : 'EXE' });
        nAct.style.display = 'inline-flex';
        nAct.textContent = t('upd_dl_btn');
      }
    }
  }

  // Navigation & Topbar bindings
  document.querySelectorAll('.tab').forEach(b => b.addEventListener('click', () => switchTab(b.dataset.tab)));
  $('kpiCpuCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiCpuTempCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiRamCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiGpuCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiGpuTempCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiDiskCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiDiskTempCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiNetCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiBatteryCard').addEventListener('click', () => switchTab('hardware'));
  $('kpiProcsCard').addEventListener('click', () => switchTab('processes'));
  $('kpiPortsCard').addEventListener('click', () => switchTab('ports'));
  $('btnCustomizeWidgets').addEventListener('click', () => switchTab('settings', 'sec-widgets'));
  $('updateBadge').addEventListener('click', () => switchTab('settings', 'sec-updates'));

  document.querySelectorAll('.snav-item').forEach(btn => btn.addEventListener('click', () => {
    document.querySelectorAll('.snav-item').forEach(x => x.classList.remove('active'));
    btn.classList.add('active');
    const sec = $(btn.dataset.sec);
    if (sec) sec.scrollIntoView({ behavior: 'smooth', block: 'start' });
  }));

  $('settingsScroll').addEventListener('scroll', () => {
    const sc = $('settingsScroll');
    const top = sc.scrollTop + 40;
    let activeId = 'sec-general';
    document.querySelectorAll('#view-settings .s-section').forEach(sec => {
      if (!sec.classList.contains('hidden-by-filter') && sec.offsetTop <= top) {
        activeId = sec.id;
      }
    });
    document.querySelectorAll('.snav-item').forEach(n => n.classList.toggle('active', n.dataset.sec === activeId));
  });

  document.querySelectorAll('#topCadence button').forEach(b => b.addEventListener('click', () => {
    const ms = Number(b.dataset.ms);
    patchSettings({ poll_ms: ms });
    if (ms > 0) setTimeout(requestSnapshot, 60);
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
    else if (state.tab === 'hardware') renderHardwareTab();
    else if (state.tab === 'ports') renderPorts();
    else if (state.tab === 'settings') filterSettingsRows();
  });

  window.addEventListener('keydown', (e) => {
    if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'k') {
      e.preventDefault(); $('globalSearch').focus(); $('globalSearch').select();
    } else if ((e.ctrlKey || e.metaKey) && e.key === ',') {
      e.preventDefault(); switchTab('settings');
    } else if (e.key === 'Escape') {
      $('drawer').classList.remove('open'); state.selectedPid = null;
    }
  });

  // Settings control bindings
  document.querySelectorAll('#view-settings input[type="checkbox"][data-setting]').forEach(inp => {
    inp.addEventListener('change', () => {
      const key = inp.dataset.setting;
      const val = !!inp.checked;
      patchSettings({ [key]: val });
      if (key === 'show_process_icons' || key === 'privacy_mode' ||
          key.startsWith('kpi_') || key.startsWith('hw_')) {
        setTimeout(requestSnapshot, 80);
      }
    });
  });

  document.querySelectorAll('#view-settings select[data-setting]').forEach(sel => {
    sel.addEventListener('change', () => {
      const key = sel.dataset.setting;
      patchSettings({ [key]: sel.value });
      if (key === 'default_sort') {
        state.sortBy = sel.value;
        document.querySelectorAll('#view-processes thead th').forEach(th => {
          th.classList.toggle('sorted', th.dataset.sort === state.sortBy);
        });
      }
    });
  });

  document.querySelectorAll('#view-settings .seg[data-seg]').forEach(seg => {
    seg.querySelectorAll('button').forEach(btn => btn.addEventListener('click', () => {
      const key = seg.dataset.seg;
      const raw = btn.dataset.val;
      const val = (key === 'poll_ms' || key === 'max_processes') ? Number(raw) : raw;
      patchSettings({ [key]: val });
      if (key === 'max_processes' || (key === 'poll_ms' && val > 0)) {
        setTimeout(requestSnapshot, 80);
      }
    }));
  });

  // Action buttons
)JS";

    static constexpr const char* kScriptJs4 = R"JS(
  $('btnPickFile').addEventListener('click', () => send({ action: 'pick_file' }));
  $('btnPickFolder').addEventListener('click', () => send({ action: 'pick_folder' }));
  $('btnScanLocks').addEventListener('click', () => {
    const p = $('lockPathInput').value.trim();
    if (!p) return showToast(t('toast_enter_path'), true);
    send({ action: 'locks', path: p });
  });
  $('lockPathInput').addEventListener('keydown', (e) => { if (e.key === 'Enter') $('btnScanLocks').click(); });
  $('btnRefreshPorts').addEventListener('click', () => requestPorts());
  $('btnCloseDrawer').addEventListener('click', () => { $('drawer').classList.remove('open'); state.selectedPid = null; });

  $('btnPrivacy').addEventListener('click', () => {
    const next = !state.privacy;
    patchSettings({ privacy_mode: next });
    setTimeout(requestSnapshot, 60);
    showToast(next ? t('toast_privacy_on') : t('toast_privacy_off'));
  });

  $('btnCopyMcp').addEventListener('click', () => {
    navigator.clipboard.writeText($('mcpConfigCode').textContent).then(() => showToast(t('toast_mcp_copied')));
  });
  $('btnCopyCli').addEventListener('click', () => {
    navigator.clipboard.writeText($('cliCheatCode').textContent).then(() => showToast(t('toast_cli_copied')));
  });

  $('privBadge').addEventListener('click', () => { if (!state.isElevated) send({ action: 'elevate' }); });
  $('btnSettingsElevate').addEventListener('click', () => { if (!state.isElevated) send({ action: 'elevate' }); });
  $('btnWinMin').addEventListener('click', () => send({ action: 'win_minimize' }));
  $('btnWinMax').addEventListener('click', () => send({ action: 'win_toggle_maximize' }));
  $('btnWinClose').addEventListener('click', () => send({ action: 'win_close' }));
  $('topbar').addEventListener('mousedown', (e) => {
    if (state.nativeNcDrag || e.button !== 0) return;
    if (e.target.closest('button, input, select, .top-controls, .win-controls')) return;
    send({ action: 'win_drag' });
  });
  $('topbar').addEventListener('dblclick', (e) => {
    if (state.nativeNcDrag) return;
    if (e.target.closest('button, input, select, .top-controls, .win-controls')) return;
    send({ action: 'win_toggle_maximize' });
  });
  $('btnOpenConfigDir').addEventListener('click', () => send({ action: 'open_settings_dir' }));
  $('btnLinkGithub').addEventListener('click', () => send({ action: 'open_url', url: 'https://github.com/ring3labs/procray' }));
  $('btnLinkSite').addEventListener('click', () => send({ action: 'open_url', url: 'https://ring3labs.dev' }));
  $('btnCheckUpdate').addEventListener('click', () => send({ action: 'check_update', manual: true }));
  $('btnDownloadUpdate').addEventListener('click', () => send({ action: 'download_update', auto_install: true }));
  $('btnApplyUpdate').addEventListener('click', () => send({ action: 'install_update' }));
  $('btnOpenRelease').addEventListener('click', () => {
    if (state.update.release_url) send({ action: 'open_url', url: state.update.release_url });
  });
  $('btnToggleNotesLang').addEventListener('click', () => {
    state.showOriginalNotes = !state.showOriginalNotes;
    renderUpdateUi();
  });
  $('btnUpdNoticeAct').addEventListener('click', () => {
    if (state.update.status === 'ready') send({ action: 'install_update' });
    else if (state.update.status === 'available') send({ action: 'download_update', auto_install: true });
  });
  $('btnUpdNoticeDetails').addEventListener('click', () => switchTab('settings', 'sec-updates'));
  const dismissNotice = () => {
    state.dismissedUpdateVer = state.update.latest_version || '';
    renderUpdateUi();
  };
  $('btnUpdNoticeLater').addEventListener('click', dismissNotice);
  $('btnUpdNoticeClose').addEventListener('click', dismissNotice);

  function disarmReset() {
    clearTimeout(state.resetTimer);
    state.resetArmed = false;
    const b = $('btnResetSettings');
    b.classList.remove('armed');
    b.textContent = t('s_reset_btn');
  }
  $('btnResetSettings').addEventListener('click', (e) => {
    e.stopPropagation();
    if (state.resetArmed) {
      disarmReset();
      send({ action: 'reset_settings' });
    } else {
      state.resetArmed = true;
      const b = $('btnResetSettings');
      b.classList.add('armed');
      b.textContent = t('s_reset_confirm');
      state.resetTimer = setTimeout(disarmReset, 3500);
    }
  });

  function disarmKill() {
    clearTimeout(state.armedTimer);
    state.armedPid = null;
    document.querySelectorAll('.btn-kill.armed').forEach(b => {
      b.classList.remove('armed');
      b.textContent = b.dataset.orig || t('end_proc');
    });
  }

  document.body.addEventListener('click', (e) => {
    if (e.target.id !== 'btnResetSettings') disarmReset();
    const killBtn = e.target.closest('[data-kill-pid]');
    if (killBtn) {
      e.stopPropagation();
      const pid = Number(killBtn.dataset.killPid);
      if (!state.settings.confirm_kill || (killBtn.classList.contains('armed') && state.armedPid === pid)) {
        disarmKill();
        send({ action: 'kill', pid });
      } else {
        disarmKill();
        state.armedPid = pid;
        killBtn.classList.add('armed');
        killBtn.textContent = t('confirm_q');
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
        state.version = msg.version || '1.5.0';
        $('verBadge').textContent = 'v' + state.version;
        state.exePath = msg.exe_path || 'procray.exe';
        state.isElevated = !!msg.is_elevated;
        state.minimized = !!msg.started_minimized;
        state.maximized = !!msg.is_maximized;
        if (typeof msg.native_nc_drag === 'boolean') state.nativeNcDrag = msg.native_nc_drag;
        if (msg.settings) {
          applySettingsState(msg.settings, true);
        } else {
          renderWinControls();
        }
        if (msg.privacy_default && !state.privacy) {
          state.privacy = true;
          $('btnPrivacy').classList.add('primary');
        }
        updateMcpConfig();
        if (msg.initial_tab && msg.initial_tab !== state.tab) {
          switchTab(msg.initial_tab);
        }
        break;
      case 'settings_state':
        applySettingsState(msg.settings, false);
        break;
      case 'update_state': {
        state.update = Object.assign({}, state.update, msg);
        if (msg.status === 'available' || msg.status === 'ready') {
          state.showOriginalNotes = false;
        }
        renderUpdateUi();
        if (msg.manual && msg.status === 'up_to_date') showToast(t('toast_up_to_date'));
        if (msg.status === 'available' && msg.latest_version && !state.settings.notify_updates) {
          showToast(t('toast_update_found', { ver: msg.latest_version }));
        }
        if (msg.status === 'ready' && msg.latest_version && !state.settings.notify_updates) {
          showToast(t('toast_update_ready', { ver: msg.latest_version }));
        }
        if (msg.manual && msg.status === 'error') {
          showToast(formatUpdateError(msg), true);
        }
        break;
      }
      case 'snapshot':
        mergeIcons(msg.icons);
        renderSnapshot(msg.data, msg.listening_ports, true, msg.hardware);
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
        showToast(r.ok ? t('toast_terminated', { name: r.process_name || 'PID ' + r.pid }) : (r.message || 'Failed'), !r.ok);
        if (r.ok) {
          if (state.tab === 'locks' && $('lockPathInput').value.trim()) send({ action: 'locks', path: $('lockPathInput').value.trim() });
          if (state.tab === 'ports') requestPorts();
          requestSnapshot();
          if (state.selectedPid === r.pid) $('drawer').classList.remove('open');
        }
        break;
      }
      case 'toast': {
        const codeMap = {
          revealed: 'toast_revealed',
          reveal_failed: 'toast_reveal_failed',
          elevate_cancelled: 'toast_elevate_cancelled',
          settings_reset: 'toast_settings_reset',
          upd_no_staged: 'toast_upd_no_staged'
        };
        const text = (msg.code && codeMap[msg.code]) ? t(codeMap[msg.code]) : (msg.message || '');
        showToast(text, !msg.ok);
        break;
      }
      case 'window_state':
        state.minimized = !!msg.minimized;
        if (typeof msg.maximized === 'boolean') {
          state.maximized = msg.maximized;
          renderWinControls();
        }
        if (!state.minimized) requestSnapshot();
        break;
      case 'window_focus':
        document.body.classList.toggle('unfocused', !msg.focused);
        break;
      case 'switch_tab':
        if (msg.tab) switchTab(msg.tab, msg.scroll || undefined);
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
    html.reserve(190000);
    html += kHeadCss1;
    html += kHeadCss2;
    html += kHeadCss3;
    html += kHeadCss4;
    html += kBodyHtml1;
    html += kBodyHtmlHw;
    html += kBodyHtml2;
    html += kBodyHtmlWidgets;
    html += kBodyHtml3;
    html += kI18nJs1;
    html += kI18nJs1Ru;
    html += kI18nJs2;
    html += kI18nJsHw;
    html += kI18nJsUpd;
    html += kI18nJsUpd2;
    html += kI18nJsTray;
    html += kScriptJs1;
    html += kScriptJs2;
    html += kScriptJsHw;
    html += kScriptJsHw2;
    html += kScriptJsCpuTemp;
    html += kScriptJs3;
    html += kScriptJs4;
    return html;
}

} // namespace procray
