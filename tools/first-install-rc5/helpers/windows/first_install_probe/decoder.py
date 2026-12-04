# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Crystallwallet UG (haftungsbeschränkt)
"""Offline strict CDC decoder. No serial/USB/device operations."""
import re

TOKEN = 'e37c67c9b3804ad8a2c4788da12ce1d4'


def parse_capture(data: bytes):
    if not isinstance(data, bytes) or len(data) > 4096:
        raise ValueError('capture size/type')
    lines = data.decode('ascii', 'strict').replace('\r\n', '\n').splitlines()
    if len(lines) != 10 or any(len(line) > 255 for line in lines):
        raise ValueError('capture line count/length')
    expected = {0: f'BN_JEDEC_PROBE1 BEGIN nonce={TOKEN}',
                1: 'STATUS phase=40 code=0', 4: 'STATUS phase=41 code=0',
                5: 'STATUS phase=50 code=0', 6: 'STATUS phase=57 code=0',
                9: f'BN_JEDEC_PROBE1 RESULT PASS bytes=3 nonce={TOKEN}'}
    if any(lines[i] != value for i, value in expected.items()):
        raise ValueError('sequence/token/status mismatch')
    if lines[2] != ('STATE chip=00000003 rom=00000004 package=00000000 critical=00000000 '
                    'accesskeys=00000001 watchdog_entry=40000000'):
        raise ValueError('public identity mismatch')
    match = re.fullmatch(r'BOOT reason=00000001 word=([0-9a-f]{8}) diagnostic=([0-9a-f]{8}) '
                         r'param0=20000000 param1=00082000 timer_ctrl=([0-9a-f]{8})', lines[3])
    if not match:
        raise ValueError('boot structure')
    word, _, timer = (int(value,16) for value in match.groups())
    if ((word >> 8) & 255) != 3 or timer & 0xff000000 != 0x40000000 or not 1 <= (timer & 0xffffff) <= 10000000:
        raise ValueError('boot context')
    match = re.fullmatch(r'IDENTITY jedec=([0-9a-f]{6}) chip=3 rom=4 package=0 nonce='+TOKEN, lines[7])
    if not match or match[1] in ('000000', 'ffffff'):
        raise ValueError('JEDEC structure')
    jedec = match[1]
    profile = re.fullmatch(r'PROFILE status=(\d{1,2}) capacity=(\d{1,10}) page=(\d{1,10}) '
                           r'sector=(\d{1,10}) pp_us=(\d{1,10}) erase_us=(\d{1,10})', lines[8])
    if not profile:
        raise ValueError('flash profile structure')
    status, capacity, page, sector, pp_us, erase_us = map(int, profile.groups())
    if status == 0:
        if (capacity, page, sector) != (16 * 1024 * 1024, 256, 4096):
            raise ValueError('inconsistent flash geometry')
        if not (0 < pp_us <= 1900000 and 0 < erase_us <= 1900000):
            raise ValueError('invalid flash operation budget')
    elif not (1 <= status <= 14) or any((capacity, page, sector, pp_us, erase_us)):
        raise ValueError('inconsistent flash diagnostic result')
    return dict(result='PUBLIC_FLASH_PROFILE_PARSED', jedec=jedec, chip_revision=3,
                rom_revision=4, package=0, profile_ok=status == 0, profile_status=status,
                capacity_bytes=capacity, page_bytes=page, sector_bytes=sector,
                max_program_us=pp_us, max_erase_us=erase_us, build_marker=TOKEN)
