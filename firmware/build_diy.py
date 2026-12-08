# SPDX-FileCopyrightText: 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Build the RC5 DIY RP2350 ELF from a clean, isolated source copy.

No device, signing, provisioning, or package installation is performed.
"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys


FIRMWARE = Path(__file__).resolve().parent
SOURCE = FIRMWARE / "source"
REPO = FIRMWARE.parent
TARGET = "bitneryvo_wallet_ram_candidate"
RC5_SOURCE_DATE_EPOCH = json.loads((FIRMWARE / "build-lock.json").read_text(encoding="utf-8"))["source_date_epoch"]

BLOCKED_ENV = {
    "CC", "CXX", "CPP", "AS", "AR", "LD", "NM", "RANLIB", "STRIP",
    "OBJCOPY", "OBJDUMP", "CFLAGS", "CXXFLAGS", "CPPFLAGS", "ASMFLAGS",
    "LDFLAGS", "CPATH", "C_INCLUDE_PATH", "CPLUS_INCLUDE_PATH",
    "LIBRARY_PATH", "GCC_EXEC_PREFIX", "COMPILER_PATH", "PYTHONPATH",
    "PYTHONHOME", "PYTHONUSERBASE", "PYTHONSTARTUP",
}


def build_environment(sdk, source_date_epoch, toolchain_dir):
    env = {key: value for key, value in os.environ.items()
           if key.upper() not in BLOCKED_ENV and
           not key.upper().startswith(("CMAKE_", "PICO_"))}
    env["PICO_SDK_PATH"] = str(sdk)
    env["SOURCE_DATE_EPOCH"] = source_date_epoch
    if toolchain_dir:
        env["PICO_TOOLCHAIN_PATH"] = str(toolchain_dir.resolve())
    return env


def run(*argv, env=None):
    print("+", " ".join(str(arg) for arg in argv), flush=True)
    subprocess.run([str(arg) for arg in argv], check=True, env=env)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out-dir", required=True, type=Path,
                        help="new, empty directory for the isolated source and builds")
    parser.add_argument("--artwork-dir", type=Path, default=REPO / "artwork" / "interface",
                        help="public artwork inputs (default: repository artwork/interface)")
    parser.add_argument("--sparrow-png", type=Path, required=True,
                        help="separately obtained official Sparrow.png, verified by the generator")
    parser.add_argument("--sdk", type=Path,
                        help="Pico SDK directory (or set PICO_SDK_PATH)")
    parser.add_argument("--cmake", default=shutil.which("cmake"),
                        help="CMake executable (default: PATH)")
    parser.add_argument("--ninja", default=shutil.which("ninja"),
                        help="Ninja executable (default: PATH)")
    parser.add_argument("--toolchain-dir", type=Path,
                        help="ARM GNU toolchain directory (or set PICO_TOOLCHAIN_PATH)")
    parser.add_argument("--picotool-dir", type=Path,
                        help="directory containing picotoolConfig.cmake")
    parser.add_argument("--pioasm-dir", type=Path,
                        help="directory containing pioasmConfig.cmake (if no host C++ compiler)")
    parser.add_argument("--source-date-epoch", default=RC5_SOURCE_DATE_EPOCH,
                        help="build timestamp; default is the RC5 reference date")
    args = parser.parse_args()

    output = args.out_dir.resolve()
    artwork = args.artwork_dir.resolve()
    sparrow = args.sparrow_png.resolve()
    sd_export = FIRMWARE / "sd-export"
    sdk_value = args.sdk or os.environ.get("PICO_SDK_PATH")
    if not sdk_value:
        parser.error("set --sdk or PICO_SDK_PATH")
    sdk = Path(sdk_value).resolve()
    if not (sdk / "external" / "pico_sdk_import.cmake").is_file():
        parser.error(f"not a Pico SDK: {sdk}")
    if not artwork.is_dir() or not sparrow.is_file():
        parser.error("public artwork directory and local official Sparrow.png are required")
    if (output in SOURCE.parents or SOURCE == output or SOURCE in output.parents or
            output in sd_export.parents or sd_export == output or sd_export in output.parents):
        parser.error("output must not overlap the source or sd-export input")
    if output.exists() and any(output.iterdir()):
        parser.error(f"output directory is not empty: {output}")
    if not args.cmake or not Path(args.cmake).is_file():
        parser.error("provide --cmake or put cmake on PATH")
    if not args.ninja or not Path(args.ninja).is_file():
        parser.error("provide --ninja or put ninja on PATH")
    generator = SOURCE / "tools" / "generate_public_ui.py"
    if not generator.is_file():
        parser.error("public artwork generator is missing")

    output.mkdir(parents=True, exist_ok=True)
    source = output / "source"
    ns = output / "ns-build"
    main_build = output / "main-build"
    selected_toolchain = args.toolchain_dir or os.environ.get("PICO_TOOLCHAIN_PATH")
    env = build_environment(sdk, args.source_date_epoch,
                            Path(selected_toolchain) if selected_toolchain else None)
    shutil.copytree(SOURCE, source)
    shutil.copytree(sd_export, output / "sd-export")
    run(sys.executable, generator,
        "--artwork-dir", artwork, "--sparrow-png", sparrow,
        "--out-dir", source / "assets", env=env)
    cmake = str(Path(args.cmake).resolve())
    ninja = str(Path(args.ninja).resolve())
    common = (f"-DPICO_SDK_PATH={sdk.as_posix()}",
              f"-DCMAKE_MAKE_PROGRAM={Path(ninja).as_posix()}",
              f"-DPython3_EXECUTABLE={Path(sys.executable).as_posix()}")
    if args.picotool_dir:
        common += (f"-Dpicotool_DIR={args.picotool_dir.resolve().as_posix()}",)
    if args.pioasm_dir:
        common += (f"-Dpioasm_DIR={args.pioasm_dir.resolve().as_posix()}",)
    run(cmake, "-S", source / "src" / "ns_usb", "-B", ns, "-G", "Ninja", *common,
        "-DCMAKE_BUILD_TYPE=Release", "-DBWT_NATIVE_PROTOCOL=ON",
        "-DBWT_PSBT_SIGNING=ON", env=env)
    run(cmake, "--build", ns, "--target", "bitneryvo_ns_usb", env=env)
    ns_binary = ns / "bitneryvo_ns_usb.bin"
    run(sys.executable, source / "src" / "ns_usb" / "test_embed_ram_candidate.py",
        ns_binary, env=env)
    run(sys.executable, source / "src" / "ns_usb" / "embed_ram_candidate.py",
        ns_binary, ns / "generated", env=env)

    options = (
        "-DCMAKE_BUILD_TYPE=Debug", "-DBWT_DIY_CHIPID_PRODUCTION=ON",
        "-DBWT_RAM_BOOT_CANDIDATE=ON", "-DBWT_BOOT_POLICY_MODE=PRODUCTION",
        "-DBWT_ENABLE_PERSISTENT_VAULT=ON", "-DBWT_NATIVE_PROTOCOL=ON",
        "-DBWT_PSBT_SIGNING=ON", "-DBWT_EXPERIMENTAL_OWN_SHA2=ON",
        "-DBWT_EXPERIMENTAL_OWN_KDF=ON", "-DBWT_R5_AB=OFF",
        "-DBWT_DIY_RAM_TEST=OFF", f"-DBWT_NS_IMAGE_DIR={ns.as_posix()}",
    )
    run(cmake, "-S", source, "-B", main_build, "-G", "Ninja", *common, *options, env=env)
    run(cmake, "--build", main_build, "--target", TARGET, env=env)
    elf = main_build / f"{TARGET}.raw.elf"
    if not elf.is_file() or elf.stat().st_size == 0 or elf.read_bytes()[:4] != b"\x7fELF":
        raise RuntimeError(f"missing or invalid ELF: {elf}")
    print(f"ELF: {elf}")
    print(f"SHA-256: {hashlib.sha256(elf.read_bytes()).hexdigest()}")


if __name__ == "__main__":
    main()
