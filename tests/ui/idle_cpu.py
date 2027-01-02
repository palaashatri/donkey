#!/usr/bin/env python3
"""Measure idle CPU of the desktop shell (#401) across Linux, macOS and Windows.

Opens a binary, waits for initial loading and analysis to settle, and reads the
process's user + kernel CPU time over a sampling window. An unpaced loop draws
every frame (>80% of one core on software rendering); an idle paced loop sleeps
between checks and skips identical draw submissions.

Usage:
    idle_cpu.py <donkey> <binary> <max_percent_of_one_core>
                [--settle SECONDS] [--sample SECONDS]
"""

from __future__ import annotations

import argparse
import ctypes
import os
import shutil
import subprocess
import sys
import tempfile
import time


def _parse_proc_stat_cpu_seconds(stat_text: str, clk_tck: int) -> float:
    """Parse utime + stime (fields 14 and 15) from Linux /proc/<pid>/stat."""
    rparen = stat_text.rfind(")")
    if rparen < 0:
        raise ValueError(f"malformed /proc/stat line: {stat_text!r}")
    # After ') ', field index 0 is state (field 3), so utime (field 14) is index 11
    # and stime (field 15) is index 12.
    fields = stat_text[rparen + 1 :].split()
    if len(fields) < 13:
        raise ValueError(f"too few fields in /proc/stat: {stat_text!r}")
    utime = int(fields[11])
    stime = int(fields[12])
    return (utime + stime) / float(clk_tck)


def _parse_ps_time_seconds(text: str) -> float:
    """Parse BSD/POSIX `ps -o time=` output ([D-][HH:]MM:SS[.frac]) to seconds."""
    raw = text.strip()
    if not raw:
        raise ValueError("empty ps CPU time output")
    days = 0
    if "-" in raw:
        day_part, raw = raw.split("-", 1)
        days = int(day_part)
    parts = raw.split(":")
    if len(parts) == 1:
        seconds = float(parts[0])
    elif len(parts) == 2:
        seconds = int(parts[0]) * 60 + float(parts[1])
    elif len(parts) == 3:
        seconds = int(parts[0]) * 3600 + int(parts[1]) * 60 + float(parts[2])
    else:
        raise ValueError(f"unrecognized ps time format: {text!r}")
    return days * 86400.0 + seconds


def _process_cpu_seconds_windows(pid: int) -> float:
    PROCESS_QUERY_LIMITED_INFORMATION = 0x1000

    class FILETIME(ctypes.Structure):
        _fields_ = [("dwLowDateTime", ctypes.c_uint32), ("dwHighDateTime", ctypes.c_uint32)]

    kernel32 = ctypes.WinDLL("kernel32", use_last_error=True)
    kernel32.OpenProcess.argtypes = [ctypes.c_uint32, ctypes.c_int, ctypes.c_uint32]
    kernel32.OpenProcess.restype = ctypes.c_void_p
    kernel32.GetProcessTimes.argtypes = [
        ctypes.c_void_p,
        ctypes.POINTER(FILETIME),
        ctypes.POINTER(FILETIME),
        ctypes.POINTER(FILETIME),
        ctypes.POINTER(FILETIME),
    ]
    kernel32.GetProcessTimes.restype = ctypes.c_int
    kernel32.CloseHandle.argtypes = [ctypes.c_void_p]
    kernel32.CloseHandle.restype = ctypes.c_int

    handle = kernel32.OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, 0, pid)
    if not handle:
        err = ctypes.get_last_error()
        raise OSError(f"OpenProcess({pid}) failed with Win32 error {err}")
    try:
        creation = FILETIME()
        exit_time = FILETIME()
        kernel_time = FILETIME()
        user_time = FILETIME()
        if not kernel32.GetProcessTimes(
            handle,
            ctypes.byref(creation),
            ctypes.byref(exit_time),
            ctypes.byref(kernel_time),
            ctypes.byref(user_time),
        ):
            err = ctypes.get_last_error()
            raise OSError(f"GetProcessTimes({pid}) failed with Win32 error {err}")
    finally:
        kernel32.CloseHandle(handle)

    kernel_100ns = (kernel_time.dwHighDateTime << 32) | kernel_time.dwLowDateTime
    user_100ns = (user_time.dwHighDateTime << 32) | user_time.dwLowDateTime
    return (kernel_100ns + user_100ns) / 1e7


def read_process_cpu_seconds(pid: int) -> float:
    if sys.platform.startswith("linux"):
        with open(f"/proc/{pid}/stat", encoding="ascii", errors="replace") as f:
            stat_text = f.read()
        clk_tck = os.sysconf("SC_CLK_TCK")
        return _parse_proc_stat_cpu_seconds(stat_text, clk_tck)
    if sys.platform == "win32":
        return _process_cpu_seconds_windows(pid)
    # macOS and other POSIX/BSD systems.
    ps_bin = shutil.which("ps") or "/bin/ps"
    out = subprocess.check_output(
        [ps_bin, "-p", str(pid), "-o", "time="],
        text=True,
        stderr=subprocess.STDOUT,
    )
    return _parse_ps_time_seconds(out)


def _sleep_while_alive(proc: subprocess.Popen[bytes], seconds: float) -> bool:
    deadline = time.monotonic() + seconds
    while True:
        if proc.poll() is not None:
            return False
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            return proc.poll() is None
        time.sleep(min(0.25, remaining))


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="Measure idle CPU of the Donkey desktop shell.")
    parser.add_argument("donkey", help="Path to the donkey executable")
    parser.add_argument("binary", help="Path to a binary fixture to open")
    parser.add_argument("max_percent", type=float, help="Maximum allowed idle CPU (% of one core)")
    parser.add_argument("--settle", type=float, default=20.0, help="Settle duration in seconds")
    parser.add_argument("--sample", type=float, default=10.0, help="Sample duration in seconds")
    args = parser.parse_args(argv)

    config_dir = tempfile.mkdtemp(prefix="donkey-idle-cpu-")
    try:
        with tempfile.TemporaryFile(mode="w+b") as stderr_file:
            proc: subprocess.Popen[bytes] | None = None
            try:
                proc = subprocess.Popen(
                    [
                        args.donkey,
                        "--renderer",
                        "software",
                        "--no-vsync",
                        "--config-dir",
                        config_dir,
                        args.binary,
                    ],
                    stdout=subprocess.DEVNULL,
                    stderr=stderr_file,
                )
                if not _sleep_while_alive(proc, args.settle):
                    stderr_file.seek(0)
                    detail = stderr_file.read(4096).decode("utf-8", errors="replace").strip()
                    print(
                        f"donkey exited during settle window with code {proc.returncode}: {detail}",
                        file=sys.stderr,
                    )
                    return 1

                cpu_before = read_process_cpu_seconds(proc.pid)
                wall_before = time.monotonic()
                if not _sleep_while_alive(proc, args.sample):
                    stderr_file.seek(0)
                    detail = stderr_file.read(4096).decode("utf-8", errors="replace").strip()
                    print(
                        f"donkey exited during sample window with code {proc.returncode}: {detail}",
                        file=sys.stderr,
                    )
                    return 1
                cpu_after = read_process_cpu_seconds(proc.pid)
                wall_after = time.monotonic()

                wall_delta = max(wall_after - wall_before, 1e-6)
                cpu_delta = max(0.0, cpu_after - cpu_before)
                percent = (cpu_delta / wall_delta) * 100.0
                print(
                    f"idle CPU: {percent:.2f}% of one core "
                    f"(CPU {cpu_delta:.3f}s over {wall_delta:.2f}s; limit {args.max_percent:.0f}%)"
                )
                if percent > args.max_percent:
                    return 1
                return 0
            finally:
                if proc is not None and proc.poll() is None:
                    proc.terminate()
                    try:
                        proc.wait(timeout=5)
                    except subprocess.TimeoutExpired:
                        proc.kill()
                        proc.wait(timeout=5)
    finally:
        shutil.rmtree(config_dir, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
