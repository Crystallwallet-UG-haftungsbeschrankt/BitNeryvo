"""Offline structural checks only; never opens USB or a backup/key file."""
import hashlib
import json
from pathlib import Path
import struct
import subprocess

HERE = Path(__file__).resolve().parent
import os
TC = Path(os.environ['ARM_TOOLCHAIN_BIN'])
report = {'status': 'PASS_OFFLINE_ONLY', 'hardware_execution': False, 'artifacts': []}
for mode in (3,):
    stem = HERE / 'build' / 'identity_probe'
    elf = stem.with_suffix('.elf').read_bytes()
    assert elf[:7] == b'\x7fELF\x01\x01\x01'
    header = struct.unpack_from('<16sHHIIIIIHHHHHH', elf)
    assert header[2] == 40  # Arm
    assert 0x20000000 <= header[4] < 0x20070000
    segments = []
    for i in range(header[10]):
        kind, off, va, pa, fs, ms, flags, alignment = struct.unpack_from('<8I', elf, header[5] + i * header[9])
        if kind == 1 and ms:
            assert 0x20000000 <= pa < 0x20082000 and pa + ms <= 0x20082000
            assert not (pa < 0x20072020 and pa + ms > 0x20070000), 'Reserved challenge overlaps load segment'
            segments.append({'physical_address': hex(pa), 'file_size': fs, 'memory_size': ms})
    symbols = subprocess.check_output([str(TC/'arm-none-eabi-nm.exe'), '-n', str(stem.with_suffix('.elf'))], text=True)
    for forbidden in ('flash_range_erase', 'flash_range_program', 'rom_otp_access', 'rom_flash_op', 'usb_reset_interface_control_xfer_cb', 'tud_cdc_line_coding_cb'):
        assert forbidden not in symbols, forbidden
    assert '__pre_init_diagnostic_early' in symbols
    symbol_map = {x.split()[-1]: int(x.split()[0], 16) for x in symbols.splitlines() if len(x.split()) >= 3}
    assert symbol_map['__pre_init_diagnostic_early'] == symbol_map['__preinit_array_start']
    assert symbol_map['__StackBottom'] == 0x20081000
    assert symbol_map['__StackTop'] == 0x20082000
    def elf_bytes(address, size):
        for i in range(header[10]):
            kind, off, va, pa, fs, ms, flags, alignment = struct.unpack_from('<8I', elf, header[5] + i * header[9])
            if kind == 1 and va <= address and address + size <= va + fs:
                return elf[off+address-va:off+address-va+size]
        raise AssertionError('Address not in file-backed ELF segment')
    device = elf_bytes(symbol_map['usbd_desc_device'], 18)
    assert device[:4] == bytes.fromhex('12010002')  # USB2.0, device descriptor
    assert struct.unpack_from('<HH', device, 8) == (0x2e8a, 0x0009)
    assert device[16] == 3  # serial-string index
    cfg = elf_bytes(symbol_map['usbd_desc_cfg'], 75)
    assert cfg[:5] == bytes.fromhex('09024b0002')  # CDC2 interfaces, no reset interface
    assert 'flash_start_xip' in symbols and 'flash_flush_cache' in symbols and 'flash_do_cmd_cs' in symbols
    assert 'tud_task' in symbols
    bss = next(int(x.split()[0], 16) for x in symbols.splitlines() if x.endswith(' __bss_end__'))
    assert bss < 0x20070000
    uf2 = stem.with_suffix('.uf2').read_bytes()
    assert len(uf2) % 512 == 0
    targets = set()
    count = len(uf2) // 512
    for i in range(count):
        block = uf2[i*512:(i+1)*512]
        magic0, magic1, flags, address, size, number, total, family = struct.unpack_from('<8I', block)
        assert (magic0, magic1, struct.unpack_from('<I', block, 508)[0]) == (0x0a324655, 0x9e5d5157, 0x0ab16f30)
        assert flags == 0x2000 and family == 0xe48bff59 and size == 256
        assert number == i and total == count
        assert 0x20000000 <= address and address + size <= 0x20070000
        assert address not in targets
        targets.add(address)
    entry = {'mode': mode, 'segments': segments, 'uf2_blocks': count,
             'usb_vid': '0x2e8a', 'usb_pid': '0x0009', 'usb_interfaces': 2,
             'uf2_min_address': hex(min(targets)), 'uf2_end_address': hex(max(targets)+256),
             'bss_end': hex(bss), 'hashes': {}}
    for suffix in ('.elf', '.uf2', '.bin'):
        data = stem.with_suffix(suffix).read_bytes()
        entry['hashes'][suffix] = hashlib.sha256(data).hexdigest()
    report['artifacts'].append(entry)
report['source_hashes'] = {str(path.relative_to(HERE)): hashlib.sha256(path.read_bytes()).hexdigest()
    for path in (HERE/'diagnostic.c', HERE/'CMakeLists.txt', HERE/'build.ps1')}
output = json.dumps(report, indent=2) + '\n'
(HERE/'OFFLINE-REPORT.json').write_text(output, encoding='utf-8')
print(output)
