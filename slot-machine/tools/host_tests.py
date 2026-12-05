"""Biên dịch và chạy bộ kiểm thử đơn vị C++17 trên máy tính."""

from __future__ import annotations

import glob
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LOGIC_SOURCES = (
    "src/display_7seg_v1729.cpp",
    "src/input_buttons.cpp",
    "src/rng_lfsr.cpp",
    "src/fsm_game.cpp",
    "src/led_fx.cpp",
)
COMPILE_FLAGS = ("-std=c++17", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-I", "src")


def venv_python() -> Path | None:
    """Trả về đường dẫn Python trong venv cục bộ của PlatformIO nếu tồn tại."""
    base = os.environ.get("LOCALAPPDATA")
    if not base:
        return None
    python = Path(base) / "slot-machine" / "pio-venv" / "Scripts" / "python.exe"
    return python if python.exists() else None


def compiler_command() -> list[str]:
    """Tìm lệnh trình biên dịch C++ khả dụng (CXX, g++, clang++ hoặc ziglang)."""
    specified = os.environ.get("CXX")
    if specified:
        return specified.split()
    for name in ("g++", "clang++"):
        if shutil.which(name):
            return [name]
    candidates: list[Path] = []
    for python in (venv_python(), Path(sys.executable)):
        if python is not None and python.exists() and python not in candidates:
            candidates.append(python)
    for python in candidates:
        command = [str(python), "-m", "ziglang", "c++"]
        try:
            probe = subprocess.run(
                command + ["--version"],
                stdout=subprocess.DEVNULL,
                stderr=subprocess.DEVNULL,
                check=False,
            )
        except OSError:
            continue
        if probe.returncode == 0:
            return command
    print("ERROR: no C++ compiler found. Run:  py -3.12 tools\\setup_pio.py", flush=True)
    sys.exit(1)


def main() -> int:
    """Biên dịch mã nguồn logic cùng các tệp kiểm thử và thực thi."""
    tests = sorted(glob.glob(str(ROOT / "host_tests" / "*.cpp")))
    if not tests:
        print("ERROR: no test files in host_tests/", flush=True)
        return 1
    executable = Path(tempfile.gettempdir()) / "slot-machine-host-tests.exe"
    command = compiler_command()
    print(f"Compiler: {' '.join(command)}", flush=True)
    sources = [ROOT / name for name in LOGIC_SOURCES] + [Path(name) for name in tests]
    build = command + list(COMPILE_FLAGS) + [str(path) for path in sources] + ["-o", str(executable)]
    print(f"Compiling {len(sources)} file(s) ...", flush=True)
    subprocess.run(build, check=True)
    print("Running host tests ...", flush=True)
    return subprocess.run([str(executable)], check=False).returncode


if __name__ == "__main__":
    try:
        sys.exit(main())
    except subprocess.CalledProcessError as error:
        print(f"ERROR: build failed with exit code {error.returncode}.", flush=True)
        sys.exit(error.returncode or 1)
