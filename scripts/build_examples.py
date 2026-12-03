"""Build all 8 consolidated 32Blit C Examples against the Atlas OS C SDK."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
WORKSPACE = ROOT.parent

EXAMPLES = [
    "01_graphics_lab",
    "02_tilemap_worlds",
    "03_effects_3d",
    "04_audio_studio",
    "05_motion_and_input",
    "06_system_and_storage",
    "07_arcade_action",
    "08_platformer_game",
]


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--only", choices=EXAMPLES, help="Build only one example")
    ap.add_argument("--sdk", type=Path, default=WORKSPACE / "My32Blit_AtlasOs/kernel/src")
    ap.add_argument("--tools", type=Path, default=WORKSPACE / "My32Blit_C_Tools")
    args = ap.parse_args()

    sdk = args.sdk.resolve()
    tools = args.tools.resolve()
    toolchain = sdk / "cmake/toolchains/gcc-arm-none-eabi.cmake"
    assert toolchain.is_file(), f"Toolchain not found: {toolchain}"

    env = dict(os.environ)
    clt = Path("C:/ST/STM32CubeCLT_1.22.0")
    if clt.is_dir():
        env["PATH"] = str(clt / "GNU-tools-for-STM32/bin") + ";" + str(clt / "Ninja/bin") + ";" + env["PATH"]
        cmake = str(clt / "CMake/bin/cmake.exe")
    else:
        cmake = "cmake"

    targets = [args.only] if args.only else EXAMPLES
    results = []
    failed = 0

    for name in targets:
        src = ROOT / name
        bld = ROOT / "build" / name
        bld.mkdir(parents=True, exist_ok=True)
        cfg_cmd = [
            cmake, "-S", str(src), "-B", str(bld), "-G", "Ninja",
            "-DCMAKE_BUILD_TYPE=MinSizeRel",
            f"-DCMAKE_TOOLCHAIN_FILE={toolchain}",
            f"-DBLIT_SDK_DIR={sdk.as_posix()}",
            f"-DTOOLS_DIR={tools.as_posix()}",
            f"-DPython3_EXECUTABLE={sys.executable}",
        ]
        bld_cmd = [cmake, "--build", str(bld), "-j8"]

        r1 = subprocess.run(cfg_cmd, env=env, capture_output=True, text=True, errors="replace")
        if r1.returncode != 0:
            failed += 1
            results.append(dict(name=name, status="cfg_failed", log=(r1.stdout + r1.stderr)[-1200:]))
            print(f"[CFGFAIL] {name}\n{(r1.stdout + r1.stderr)[-800:]}")
            continue
        r2 = subprocess.run(bld_cmd, env=env, capture_output=True, text=True, errors="replace")
        blit_file = bld / f"{name}.blit"
        if r2.returncode != 0 or not blit_file.is_file():
            failed += 1
            results.append(dict(name=name, status="build_failed", log=(r2.stdout + r2.stderr)[-1200:]))
            print(f"[BUILDFAIL] {name}\n{(r2.stdout + r2.stderr)[-800:]}")
            continue

        data = blit_file.read_bytes()
        rec = dict(name=name, status="passed", bytes=len(data), sha256=hashlib.sha256(data).hexdigest())
        results.append(rec)
        print(f"[PASS] {name:24s} {len(data):7d} B  sha256={rec['sha256'][:12]}")

    (ROOT / "build/examples-summary.json").write_text(json.dumps(results, indent=2) + "\n", encoding="utf8")
    print(f"\nSummary: {len(targets) - failed}/{len(targets)} passed")
    return 1 if failed else 0


if __name__ == "__main__":
    raise SystemExit(main())
