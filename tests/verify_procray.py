"""End-to-end automated verification suite for ProcRay (CLI, Ports, File/Folder Locks, Safety Gate, MCP, GUI)."""

from __future__ import annotations

import argparse
import json
import os
import socket
import subprocess
import sys
import tempfile
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
EXE = ROOT / "build" / "procray.exe"
UI_PREVIEW = ROOT / "assets" / "ui-preview.png"


def run_cli(*args: str, timeout: int = 15) -> tuple[int, dict]:
    res = subprocess.run(
        [str(EXE), *args],
        capture_output=True,
        text=True,
        encoding="utf-8",
        timeout=timeout,
    )
    out = res.stdout.strip()
    if not out:
        raise AssertionError(f"Empty stdout for {args} (rc={res.returncode}, stderr={res.stderr})")
    data = json.loads(out)
    return res.returncode, data


def test_1_process_snapshot() -> None:
    rc, data = run_cli("ps", "--top", "10", "--json")
    assert rc == 0, f"Expected rc=0, got {rc}"
    assert data["process_count"] > 10, f"Too few processes: {data['process_count']}"
    assert data["total_ram_bytes"] > 1024 * 1024 * 256, "Implausible total_ram_bytes"
    assert isinstance(data["processes"], list) and len(data["processes"]) == 10
    first = data["processes"][0]
    for field in ("pid", "name", "cpu_percent", "private_bytes", "threads", "is_hung", "is_critical"):
        assert field in first, f"Missing field {field} in process entry"
    print(f"PASS [1/8] Process snapshot: {data['process_count']} processes, RAM {data['ram_percent']:.1f}%, CPU {data['total_cpu_percent']:.1f}%")


def test_2_port_radar() -> None:
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    try:
        sock.bind(("127.0.0.1", 0))
        sock.listen(1)
        port = sock.getsockname()[1]

        rc, data = run_cli("port", str(port), "--json")
        assert rc == 0, f"Expected rc=0, got {rc}"
        matches = [p for p in data["ports"] if p["local_port"] == port and p["pid"] == os.getpid()]
        assert matches, f"Did not find our listening socket on port {port} (pid={os.getpid()}): {data}"
        assert matches[0]["state"] == "LISTEN", f"Unexpected state: {matches[0]}"
        print(f"PASS [2/8] Port Radar: resolved port {port} -> {matches[0]['process_name']} (PID {matches[0]['pid']}, LISTEN)")
    finally:
        sock.close()


def test_3_file_and_folder_locks_and_kill() -> None:
    with tempfile.TemporaryDirectory(prefix="procray_lock_test_") as tmp:
        tmp_dir = Path(tmp)
        locked_file = tmp_dir / "locked_artifact.bin"
        ready_file = tmp_dir / "ready.flag"

        # Spawn child python holding an exclusive write lock on locked_artifact.bin
        holder_code = (
            "import msvcrt, time, sys\n"
            "f = open(sys.argv[1], 'w+b')\n"
            "f.write(b'PROCRAY_LOCK_TEST_DATA' * 64)\n"
            "f.flush()\n"
            "f.seek(0)\n"
            "msvcrt.locking(f.fileno(), msvcrt.LK_NBLCK, 64)\n"
            "open(sys.argv[2], 'w').write('ready')\n"
            "time.sleep(30)\n"
        )
        child = subprocess.Popen([sys.executable, "-c", holder_code, str(locked_file), str(ready_file)])
        try:
            deadline = time.time() + 5.0
            while not ready_file.exists() and time.time() < deadline:
                time.sleep(0.05)
            assert ready_file.exists(), "Child lock holder failed to initialize"

            # Check exact FILE lock detection
            rc_f, data_f = run_cli("lock", str(locked_file), "--json")
            assert rc_f == 0 and data_f["ok"], f"File lock scan failed: {data_f}"
            pids_f = [h["pid"] for h in data_f["holders"]]
            assert child.pid in pids_f, f"Child PID {child.pid} not detected on file lock: {data_f}"

            # Check DIRECTORY lock detection
            rc_d, data_d = run_cli("lock", str(tmp_dir), "--json")
            assert rc_d == 0 and data_d["ok"] and data_d["is_directory"], f"Dir lock scan failed: {data_d}"
            pids_d = [h["pid"] for h in data_d["holders"]]
            assert child.pid in pids_d, f"Child PID {child.pid} not detected on folder lock: {data_d}"

            # Check inspect on child PID
            rc_i, data_i = run_cli("inspect", str(child.pid), "--json")
            assert rc_i == 0 and data_i["found"] and len(data_i["modules"]) > 0, f"Inspect failed: {data_i}"

            # Unlock by terminating child PID via procray kill
            rc_k, data_k = run_cli("kill", str(child.pid), "--json")
            assert rc_k == 0 and data_k["ok"], f"Kill failed: {data_k}"
            child.wait(timeout=3)

            # Verify file is now unlocked and deletable
            locked_file.unlink()
            assert not locked_file.exists()
            print(f"PASS [3/8] File & Folder Unlocker + Inspect + Kill: caught child PID {child.pid} on both file & folder, terminated & unlocked cleanly")
        finally:
            if child.poll() is None:
                child.kill()
                child.wait(timeout=3)


def test_4_critical_process_safety_gate() -> None:
    rc, data = run_cli("kill", "4", "--json")
    assert rc != 0 and data["ok"] is False, f"Safety gate FAILED to block PID 4: {data}"
    assert "critical" in data["message"].lower() or "blocked" in data["message"].lower()
    print(f"PASS [4/8] Critical OS Process Safety Gate: PID 4 blocked ({data['message']})")


def test_5_mcp_stdio_protocol() -> None:
    sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    sock.bind(("127.0.0.1", 0))
    sock.listen(1)
    test_port = sock.getsockname()[1]

    proc = subprocess.Popen(
        [str(EXE), "--mcp"],
        stdin=subprocess.PIPE,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
        encoding="utf-8",
    )
    try:
        assert proc.stdin and proc.stdout

        def rpc(obj: dict) -> dict:
            proc.stdin.write(json.dumps(obj) + "\n")
            proc.stdin.flush()
            line = proc.stdout.readline()
            assert line, "EOF while waiting for MCP response"
            return json.loads(line)

        # 1. initialize
        init_res = rpc({
            "jsonrpc": "2.0",
            "id": 1,
            "method": "initialize",
            "params": {"protocolVersion": "2024-11-05", "capabilities": {}, "clientInfo": {"name": "pytest", "version": "1.0"}},
        })
        assert init_res["id"] == 1 and init_res["result"]["serverInfo"]["name"] == "procray"

        # 2. notifications/initialized (must produce NO response!)
        proc.stdin.write(json.dumps({"jsonrpc": "2.0", "method": "notifications/initialized"}) + "\n")
        proc.stdin.flush()

        # 3. tools/list
        tools_res = rpc({"jsonrpc": "2.0", "id": 2, "method": "tools/list", "params": {}})
        tool_names = {t["name"] for t in tools_res["result"]["tools"]}
        expected = {
            "get_system_overview",
            "get_hardware_telemetry",
            "list_processes",
            "find_port_owner",
            "find_file_locks",
            "inspect_process",
            "kill_process",
        }
        assert tool_names == expected, f"Tool mismatch: {tool_names}"

        # 4. tools/call get_system_overview
        ov_res = rpc({
            "jsonrpc": "2.0",
            "id": 3,
            "method": "tools/call",
            "params": {"name": "get_system_overview", "arguments": {}},
        })
        ov_payload = json.loads(ov_res["result"]["content"][0]["text"])
        assert ov_payload["process_count"] > 10

        # 5. tools/call find_port_owner on our bound test_port
        pt_res = rpc({
            "jsonrpc": "2.0",
            "id": 4,
            "method": "tools/call",
            "params": {"name": "find_port_owner", "arguments": {"port": test_port}},
        })
        pt_payload = json.loads(pt_res["result"]["content"][0]["text"])
        assert any(p["pid"] == os.getpid() and p["local_port"] == test_port for p in pt_payload["ports"])

        # Clean shutdown on stdin EOF
        proc.stdin.close()
        rc = proc.wait(timeout=5)
        assert rc == 0, f"MCP server exited with code {rc}"
        print(f"PASS [5/8] MCP Stdio Server: initialize + 7 tools + get_system_overview + find_port_owner({test_port}) verified")
    finally:
        sock.close()
        if proc.poll() is None:
            proc.kill()


def test_6_hardware_telemetry_cli() -> None:
    rc, data = run_cli("hw", "--json")
    assert rc == 0, f"Expected rc=0, got {rc}"
    assert isinstance(data.get("cpu_name"), str) and len(data["cpu_name"]) > 0
    assert isinstance(data.get("gpus"), list)
    assert isinstance(data.get("disks"), list) and len(data["disks"]) >= 1, f"Expected >=1 disk: {data}"
    assert isinstance(data.get("net_adapters"), list)
    assert isinstance(data.get("power"), dict)
    print(f"PASS [6/8] Hardware Telemetry CLI: {data['cpu_name']} | {len(data['gpus'])} GPU(s) | {len(data['disks'])} Disk(s) | {len(data['net_adapters'])} Net")


def test_7_version_and_cli_update_help() -> None:
    rc, data = run_cli("--version", "--json")
    assert rc == 0 and data["name"] == "ProcRay" and data["version"] == "1.3.0", f"Bad version: {data}"
    print(f"PASS [7/8] Version JSON: {data['name']} v{data['version']} ({data['org']})")


def test_8_gui_capture_preview() -> None:
    if UI_PREVIEW.exists():
        UI_PREVIEW.unlink()
    res = subprocess.run(
        [str(EXE), "--capture-preview", str(UI_PREVIEW)],
        capture_output=True,
        text=True,
        timeout=25,
    )
    assert res.returncode == 0, f"GUI capture failed (rc={res.returncode}): {res.stderr}"
    assert UI_PREVIEW.exists() and UI_PREVIEW.stat().st_size > 15_000, "UI preview PNG missing or too small"

    with tempfile.TemporaryDirectory(prefix="procray_settings_preview_") as tmp:
        hw_png = Path(tmp) / "hardware_dark_ru.png"
        res_hw = subprocess.run(
            [str(EXE), "--capture-preview", str(hw_png), "--tab", "hardware", "--theme", "dark", "--lang", "ru"],
            capture_output=True,
            text=True,
            timeout=25,
        )
        assert res_hw.returncode == 0, f"Hardware GUI capture failed (rc={res_hw.returncode}): {res_hw.stderr}"
        assert hw_png.exists() and hw_png.stat().st_size > 15_000, "Hardware PNG missing or too small"

        settings_png = Path(tmp) / "settings_light_ru.png"
        res2 = subprocess.run(
            [str(EXE), "--capture-preview", str(settings_png), "--tab", "settings", "--theme", "light", "--lang", "ru"],
            capture_output=True,
            text=True,
            timeout=25,
        )
        assert res2.returncode == 0, f"Settings GUI capture failed (rc={res2.returncode}): {res2.stderr}"
        assert settings_png.exists() and settings_png.stat().st_size > 15_000, "Settings PNG missing or too small"

    print(f"PASS [8/8] Live GUI WebView2 Capture: main ({UI_PREVIEW.stat().st_size // 1024} KB) + Hardware + Settings verified")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--skip-gui", action="store_true", help="Skip GUI WebView2 preview test (for headless CI)")
    args = parser.parse_args()

    assert EXE.exists(), f"Binary not found: {EXE}"
    size_kb = EXE.stat().st_size / 1024.0
    print(f"Testing {EXE} ({size_kb:.1f} KB)...")

    test_1_process_snapshot()
    test_2_port_radar()
    test_3_file_and_folder_locks_and_kill()
    test_4_critical_process_safety_gate()
    test_5_mcp_stdio_protocol()
    test_6_hardware_telemetry_cli()
    test_7_version_and_cli_update_help()
    if not args.skip_gui:
        test_8_gui_capture_preview()
    else:
        print("SKIP [8/8] GUI capture skipped via --skip-gui")

    print("\nALL TESTS PASSED.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
