"""Cài đặt PlatformIO và ziglang vào môi trường ảo cục bộ cho project."""

from __future__ import annotations

import os
import shutil
import subprocess
import sys
from pathlib import Path

PACKAGES = ("platformio", "ziglang")


def find_python_with_venv() -> list[str]:
    """Tìm trình thông dịch Python hỗ trợ venv và ensurepip."""
    candidates = [[sys.executable]]
    launcher = shutil.which("py")
    if launcher:
        candidates.append([launcher, "-3"])
    for command in candidates:
        try:
            probe = subprocess.run(
                command + ["-c", "import venv, ensurepip"],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                check=False,
            )
        except OSError:
            continue
        if probe.returncode == 0:
            return command
    print("ERROR: no Python with venv + ensurepip found.", flush=True)
    print("       Install Python 3.12 or newer from python.org.", flush=True)
    sys.exit(1)


def main() -> int:
    """Tạo venv trong LOCALAPPDATA và cài đặt các gói công cụ build."""
    base = os.environ.get("LOCALAPPDATA")
    if not base:
        print("ERROR: LOCALAPPDATA not found - this script targets Windows.", flush=True)
        return 1

    venv = Path(base) / "slot-machine" / "pio-venv"
    python = venv / "Scripts" / "python.exe"
    pio = venv / "Scripts" / "pio.exe"

    if python.exists():
        print(f"[1/3] Virtual environment already exists: {venv}", flush=True)
    else:
        print(f"[1/3] Creating virtual environment: {venv}", flush=True)
        subprocess.run(find_python_with_venv() + ["-m", "venv", str(venv)], check=True)

    print(f"[2/3] Installing {', '.join(PACKAGES)} ...", flush=True)
    subprocess.run([str(python), "-m", "pip", "install", *PACKAGES], check=True)

    print("[3/3] Verifying ...", flush=True)
    subprocess.run([str(pio), "--version"], check=True)
    subprocess.run([str(python), "-m", "ziglang", "version"], check=True)
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main())
    except subprocess.CalledProcessError as error:
        print(f"ERROR: command failed with exit code {error.returncode}.", flush=True)
        sys.exit(error.returncode or 1)
