# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Build and run the portable source tests."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def compiler():
    cc = shutil.which("cc") or shutil.which("gcc") or shutil.which("clang")
    if cc:
        return cc, os.environ.copy(), False
    vswhere = Path(os.environ.get("ProgramFiles(x86)", "")) / "Microsoft Visual Studio/Installer/vswhere.exe"
    if not vswhere.is_file():
        raise RuntimeError("Install a C11 compiler (GCC, Clang, or Visual Studio C tools)")
    install = subprocess.check_output([
        str(vswhere), "-latest", "-products", "*", "-requires",
        "Microsoft.VisualStudio.Component.VC.Tools.x86.x64", "-property", "installationPath"
    ], text=True).strip()
    if not install:
        raise RuntimeError("Visual Studio C tools not found")
    vcvars = Path(install) / "VC/Auxiliary/Build/vcvars64.bat"
    with tempfile.TemporaryDirectory(prefix="bitneryvo-vc-") as temp:
        setup = Path(temp) / "setup.cmd"
        setup.write_text(f'@echo off\ncall "{vcvars}" >nul\nset\n', encoding="ascii")
        output = subprocess.check_output(["cmd.exe", "/d", "/c", str(setup)], text=True)
    env = os.environ.copy()
    for line in output.splitlines():
        if "=" in line and not line.startswith("="):
            key, value = line.split("=", 1)
            env[key] = value
    cc = shutil.which("cl.exe", path=env.get("Path", env.get("PATH")))
    if not cc:
        raise RuntimeError("cl.exe not found after Visual Studio setup")
    return cc, env, True


def main():
    cc, env, msvc = compiler()
    cases = (
        ("wallet_core", ["tests/test_wallet_core.c", "src/wallet_core.c"], ["BW_WALLET_TEST_MAIN"]),
        ("receive_qr", ["tests/test_wallet_address_qr.c", "src/wallet_address_qr.c",
                         "vendor/nayuki-qrcodegen/qrcodegen.c"], []),
        ("public_export_protocol", ["tests/test_wallet_protocol.c", "src/wallet_protocol.c"], []),
        ("framebuffer", ["tests/review_hd_framebuffer.c", "board/bw_framebuffer.c"], []),
    )
    with tempfile.TemporaryDirectory(prefix="bitneryvo-source-test-") as temp:
        for name, sources, defines in cases:
            exe = Path(temp) / (name + (".exe" if os.name == "nt" else ""))
            files = [str(ROOT / file) for file in sources]
            if msvc:
                command = [cc, "/nologo", "/std:c11", "/W3", "/TC",
                           "/I" + str(ROOT / "src"), *("/D" + d for d in defines),
                           *files, "/Fe:" + str(exe)]
            else:
                command = [cc, "-std=c11", "-Wall", "-Wextra", "-I", str(ROOT / "src"),
                           *("-D" + d for d in defines), *files, "-o", str(exe)]
            subprocess.run(command, env=env, cwd=temp, check=True)
            subprocess.run([str(exe)], env=env, cwd=temp, check=True)

        # Compile the actual RC5 collector/parser/5A adapter against hardware stubs.
        exe = Path(temp) / ("flash_profile" + (".exe" if os.name == "nt" else ""))
        files = [str(ROOT / name) for name in ("src/bn_flash_profile.c", "src/bn_sfdp_rp2350.c", "tests/sfdp/test_profile.c")]
        stubs = str(ROOT / "tests/sfdp/stubs")
        defines = ("PICO_RP2350=1", "__ARM_FEATURE_CMSE=3")
        if msvc:
            command = [cc, "/nologo", "/std:c11", "/W4", "/WX", "/TC", "/I"+stubs,
                       *("/D"+d for d in defines), *files, "/Fe:"+str(exe)]
        else:
            command = [cc, "-std=c11", "-Wall", "-Wextra", "-Werror", "-I", stubs,
                       *("-D"+d for d in defines), *files, "-o", str(exe)]
        subprocess.run(command, env=env, cwd=temp, check=True)
        subprocess.run([str(exe)], env=env, cwd=temp, check=True)

        # The reference-profile tests use an isolated, synthetic board list.
        # The product source tree never receives a test enrollment file.
        fixture = Path(temp) / "policy"
        for directory in ("src", "tests", "board"):
            (fixture / directory).mkdir(parents=True)
        shutil.copyfile(ROOT / "src/wallet_device_policy.h", fixture / "src/wallet_device_policy.h")
        probe = fixture / "tests/test_diy_chipid_policy.c"
        shutil.copyfile(ROOT / "tests/test_diy_chipid_policy.c", probe)
        (fixture / "board/enrolled_devices.inc").write_text(
            "BW_ENROLLED_DEVICE(0x1020304050607080)\n", encoding="ascii"
        )
        for name, diy in (("reference", False), ("diy", True)):
            output = fixture / (name + (".exe" if os.name == "nt" else ""))
            flags = ["BWT_BOOT_POLICY_PRODUCTION=1"]
            if diy:
                flags.append("BWT_DIY_CHIPID_PRODUCTION=1")
            if msvc:
                command = [cc, "/nologo", "/std:c11", "/W3", "/TC",
                           *("/D" + flag for flag in flags), str(probe), "/Fe:" + str(output)]
            else:
                command = [cc, "-std=c11", "-Wall", "-Wextra",
                           *("-D" + flag for flag in flags), str(probe), "-o", str(output)]
            subprocess.run(command, env=env, cwd=fixture, check=True)
            subprocess.run([str(output)], env=env, cwd=fixture, check=True)


if __name__ == "__main__":
    main()
