# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Crystallwallet UG (haftungsbeschränkt)
"""Build the pinned, local Windows RC5 laboratory candidate (not a release)."""
from __future__ import annotations

import argparse
import hashlib
import importlib.metadata as metadata
import json
from pathlib import Path, PurePosixPath
import shutil
import subprocess
import sys
import tempfile
import zipfile

HERE = Path(__file__).resolve().parent
WINDOWS = HERE.parent
CANDIDATE = HERE.parents[2]
NAME = 'BitNeryvo-RC5-Ersteinrichtung'
PICOTOOL_SHA256 = 'cc6024ab4b75279c2079f74cab2a351df75659ecf7e605cc136f0ec14351ca19'
PROBE_SHA256 = '42cf8984e278af03e203e4eaf791b8f9e694fc69738732193479c493c45e2aa5'
PACKAGES = ('first_install', 'first_install_package', 'first_install_probe',
            'first_install_commission', 'first_install_staging',
            'first_install_activation', 'first_install_workflow', 'update_helper',
            'first_install_kit')
CRYPTO = {'cryptography': '50.0.0', 'cffi': '2.1.1', 'pycparser': '3.12'}


def staged_fingerprint(stage, inputs, picotool):
    """Run the same fixed-pin verification the packaged installer will use."""
    invocation = (
        "import sys; from pathlib import Path; sys.path.insert(0, sys.argv[1]); "
        "from first_install_probe.core import ProbePaths, verify_artifacts; "
        "p = ProbePaths(Path(sys.argv[2]), Path(sys.argv[3]), Path(sys.argv[1])); "
        "print(verify_artifacts(p).fingerprint)"
    )
    return subprocess.check_output(
        [sys.executable, '-I', '-B', '-c', invocation, str(stage), str(inputs), str(picotool)],
        text=True, timeout=60).strip()


def build(output: Path, inputs: Path, picotool: Path, partition_file: Path | None = None) -> None:
    sys.path.insert(0, str(WINDOWS))
    sys.path.insert(0, str(WINDOWS / 'packaging'))
    from first_install_package import partition, TABLE_NAME, TABLE_SHA256
    from update_helper.backend_core import regular_bytes, verify_package
    from update_helper.signed_image import TRUSTED_KEY_FP
    from build_desktop import check_gui_executable, check_runtime, remove_windows_system_dlls, sha256

    check_runtime()
    if any(metadata.version(name) != version for name, version in CRYPTO.items()):
        raise RuntimeError('Cryptographic runtime differs from reviewed RC5 profile')
    firmware = verify_package(inputs)
    c_sha256 = hashlib.sha256(firmware.uf2).hexdigest()
    table = regular_bytes(partition_file if partition_file is not None else inputs / TABLE_NAME, 1024)
    partition.verify(table, TRUSTED_KEY_FP)
    if hashlib.sha256(table).hexdigest() != TABLE_SHA256:
        raise RuntimeError('Partition file differs from the RC5 release table')
    native_kit = CANDIDATE / 'native-kit'
    manifest_bytes = (native_kit / 'MANIFEST.json').read_bytes()
    if hashlib.sha256(manifest_bytes).hexdigest() != 'd64fc6b35253abaedc5082722021e9fe8c306c788d5162bb7b5da9f71a3d0018':
        raise RuntimeError('Native materials manifest differs')
    manifest = json.loads(manifest_bytes)
    if (manifest.get('files_sha256', {}).get('picotool-reader.exe') != PICOTOOL_SHA256
            or manifest.get('picotool') != '2.3.1' or manifest.get('libusb') != '1.0.29'):
        raise RuntimeError('Native reader provenance manifest differs')
    for relative, expected in manifest['files_sha256'].items():
        if sha256(native_kit / relative) != expected:
            raise RuntimeError('Native relink kit file differs: ' + relative)
    if picotool.resolve() != (native_kit / 'picotool-reader.exe').resolve():
        raise RuntimeError('Only the released native reader source is accepted')
    if sha256(picotool) != PICOTOOL_SHA256:
        raise RuntimeError('Picotool pin mismatch')
    probe = WINDOWS / 'first_install_probe' / 'assets' / 'identity_probe.uf2'
    if sha256(probe) != PROBE_SHA256:
        raise RuntimeError('SRAM probe pin mismatch')
    if output.exists() and any(output.iterdir()):
        raise RuntimeError('Output directory must be new or empty')
    output.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(prefix='bitneryvo-kit-build-') as temp:
        work = Path(temp)
        signed_set = work / 'signed-inputs'
        signed_set.mkdir()
        (signed_set / TABLE_NAME).write_bytes(table)
        (signed_set / 'C-PRODUCTION.signed.uf2').write_bytes(firmware.uf2)
        stage = work / 'source'
        for folder in PACKAGES:
            for source in (WINDOWS / folder).glob('*.py'):
                if source.name.startswith('test_'):
                    continue
                if source.is_symlink() or not source.resolve().is_relative_to((WINDOWS / folder).resolve()):
                    raise RuntimeError('Unsafe source path: ' + str(source))
                target = stage / folder / source.name
                target.parent.mkdir(parents=True, exist_ok=True)
                shutil.copyfile(source, target)
        staged_probe = stage / 'first_install_probe' / 'assets' / probe.name
        staged_probe.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(probe, staged_probe)
        if sha256(staged_probe) != PROBE_SHA256:
            raise RuntimeError('SRAM probe changed while staging')
        # Source and frozen executable must carry the same final signed file pin.
        policy = stage / 'first_install_package' / '__init__.py'
        source = policy.read_text(encoding='utf-8')
        if source.count(f'FIRMWARE_SHA256 = "{c_sha256}"') != 1:
            raise RuntimeError('Source C-UF2 pin differs from verified release file')
        fingerprint = staged_fingerprint(stage, signed_set, picotool)
        entry = stage / 'launch.py'
        entry.write_text('from first_install_kit.main import main\nraise SystemExit(main())\n', encoding='utf-8')
        command = [sys.executable, '-m', 'PyInstaller', '--noconfirm', '--clean',
                   '--onedir', '--windowed', '--name', NAME, '--paths', str(stage),
                   '--hidden-import', 'serial.tools.list_ports_windows',
                   '--add-data', f'{staged_probe};first_install_probe/assets',
                   '--distpath', str(work / 'dist'), '--workpath', str(work / 'build'),
                   '--specpath', str(work), str(entry)]
        with (output / 'build.log').open('w', encoding='utf-8') as log:
            subprocess.run(command, cwd=stage, stdout=log, stderr=subprocess.STDOUT, check=True)
        package = output / NAME
        shutil.copytree(work / 'dist' / NAME, package)
        removed = remove_windows_system_dlls(package)
        exe = package / f'{NAME}.exe'
        check_gui_executable(exe)
        packaged_probe = package / '_internal' / 'first_install_probe' / 'assets' / probe.name
        if sha256(packaged_probe) != PROBE_SHA256:
            raise RuntimeError('Frozen SRAM probe missing or changed')
        (package / 'native').mkdir()
        shutil.copyfile(picotool, package / 'native' / 'picotool.exe')
        if sha256(package / 'native' / 'picotool.exe') != PICOTOOL_SHA256:
            raise RuntimeError('Packaged Picotool changed')
        (package / 'inputs').mkdir()
        for name in ('B-PARTITION.signed.uf2', 'C-PRODUCTION.signed.uf2'):
            shutil.copyfile(signed_set / name, package / 'inputs' / name)
        if staged_fingerprint(stage, package / 'inputs', package / 'native' / 'picotool.exe') != fingerprint:
            raise RuntimeError('Packaged signed set changed')
        for name in ('LICENSE', 'NOTICE', 'DISCLAIMER.md'):
            shutil.copy2(CANDIDATE / name, package / name)
        shutil.copy2(CANDIDATE / 'FIRST-INSTALL-DE-EN.md', package / 'ANLEITUNG-DE-EN.md')
        sys.path.insert(0, str(WINDOWS / 'packaging' / 'notices'))
        from bundle import bundle_notices
        bundle_notices(package / 'licenses')
        from license_bundle import copy_distribution_licenses, has_license_text
        crypto_notices = []
        for name in CRYPTO:
            copied = copy_distribution_licenses(metadata.distribution(name), package / 'licenses', name)
            if not has_license_text(copied):
                raise RuntimeError('Missing crypto runtime license: ' + name)
            crypto_notices.append({
                'name': name, 'version': CRYPTO[name],
                'license_expression': metadata.distribution(name).metadata.get('License-Expression'),
                'files': [path.relative_to(package / 'licenses').as_posix() for path in copied]})
        shutil.copytree(CANDIDATE / 'runtime-licenses', package / 'licenses' / 'runtime-addendum')
        native_licenses = package / 'licenses' / 'native'
        shutil.copytree(native_kit / 'relink', native_licenses / 'relink')
        shutil.copy2(native_kit / 'MANIFEST.json', native_licenses / 'MANIFEST.json')
        (native_licenses / 'BINARY-PROVENANCE.txt').write_text(
            'Released BitNeryvo picotool-reader.exe, Picotool 2.3.1, SHA256 '
            + PICOTOOL_SHA256 + '\n'
            'The adjacent MANIFEST.json identifies this exact reader binary and the corresponding '
            'Picotool, Pico SDK and libusb 1.0.29 source archives, reader link objects, relink '
            'script and component license notices under relink/. The bundled native/picotool.exe '
            'is a byte-identical copy renamed for this bounded SRAM diagnostic. No native writer '
            'executable is bundled. The separate application runtime notices, including Python, '
            'Tcl/Tk, PyInstaller and cryptography 50, are under licenses/. Local device acceptance '
            'and public release are separate decisions.\n', encoding='utf-8')
        (package / 'licenses' / 'CRYPTO-RUNTIME-NOTICES.json').write_text(
            json.dumps(crypto_notices, indent=2) + '\n', encoding='utf-8')
        materials = {path.relative_to(package / 'licenses').as_posix(): sha256(path)
                     for path in sorted((package / 'licenses').rglob('*')) if path.is_file()}
        (package / 'licenses' / 'MATERIALS-SHA256.json').write_text(
            json.dumps(materials, indent=2) + '\n', encoding='utf-8')
        (package / 'BUILD-INFO.json').write_text(json.dumps({
            'name': NAME, 'codesigned': False,
            'factory_erase': 'separate explicit unprovisioned-device consent and full readback', 'flash_profile': 'SFDP, bounded RC5 geometry and timings',
            'package_fingerprint': fingerprint, 'signed_firmware_sha256': c_sha256,
            'picotool_sha256': PICOTOOL_SHA256, 'sram_probe_sha256': PROBE_SHA256,
            'cryptographic_runtime': CRYPTO, 'omitted_os_dlls': removed}, indent=2) + '\n', encoding='utf-8')
        archive = output / f'{NAME}-Windows-x64.zip'
        with zipfile.ZipFile(archive, 'x', compression=zipfile.ZIP_DEFLATED) as zipped:
            for path in sorted(package.rglob('*')):
                if path.is_file():
                    zipped.write(path, f'{NAME}/{path.relative_to(package).as_posix()}')
        with zipfile.ZipFile(archive) as zipped:
            if zipped.testzip() is not None:
                raise RuntimeError('ZIP CRC check failed')
            launchers = sorted(item.filename for item in zipped.infolist()
                               if not item.is_dir() and PurePosixPath(item.filename).suffix.lower()
                               in ('.exe', '.com', '.cmd', '.bat', '.ps1'))
            expected = sorted((f'{NAME}/{NAME}.exe', f'{NAME}/native/picotool.exe'))
            if launchers != expected:
                raise RuntimeError('Unexpected executable inventory: ' + repr(launchers))
        unpacked = work / 'unpacked'
        with zipfile.ZipFile(archive) as zipped:
            zipped.extractall(unpacked)
        frozen = unpacked / NAME / f'{NAME}.exe'
        check_gui_executable(frozen)
        subprocess.run([str(frozen), '--self-test'], cwd=frozen.parent, timeout=120, check=True)
        (output / 'build-report.json').write_text(json.dumps({
            'archive': archive.name, 'sha256': sha256(archive),
            'frozen_extracted_self_test': 'PASS', 'zip_crc': 'PASS',
            'published': False, 'hardware_qualified': False,
            'picotool_sha256': PICOTOOL_SHA256, 'sram_probe_sha256': PROBE_SHA256,
            'native_relink_materials_verified': True,
            'native_redistribution_review_pending': False}, indent=2) + '\n', encoding='utf-8')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', required=True, type=Path)
    parser.add_argument('--inputs', required=True, type=Path)
    parser.add_argument('--picotool', required=True, type=Path)
    parser.add_argument('--partition', type=Path, help='Previously signed, pinned B-PARTITION file')
    args = parser.parse_args()
    build(args.out.resolve(), args.inputs.resolve(), args.picotool.resolve(), args.partition)
