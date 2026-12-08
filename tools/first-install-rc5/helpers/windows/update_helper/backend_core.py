# Copyright 2026 Crystallwallet UG (haftungsbeschrÃƒÂ¤nkt) Ã‚Â· TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Authenticated RC5/E11 Legacy update transaction. No implicit reboot/provisioning.

Transport methods are capabilities of the installed application, never loaded
from an update package. Production uses NativeTransport; tests use memory doubles.
"""
from __future__ import annotations

from dataclasses import dataclass
from pathlib import Path
import hashlib
import json
import os
import re
import stat
import time
import uuid

from . import signed_image

START, END = 0x10002000, 0x10100000
EPOCH = 11
RELEASE = '1.2.3-RC5'
FIRMWARE_NAME = 'C-PRODUCTION.signed.uf2'
# Filled only after independent verification of the signed RC5 release.
# Empty admission set intentionally blocks every package before publication.
# Canonical authenticated payload of the reviewed historical RC5 signing input.
# This pin does not prove reproduction from the public source tree. The
# production signer is checked independently.
APPROVED_IMAGE_DIGESTS = frozenset({'a7fec38967df1ab733a92140123b48cbfdf4593dca0616e114126cbd9d1f4038'})
PT_WORDS = (16, 0x31, 0x103, 0x03ffe000, 0x8000,
            0xc41fe002, 0xc4021001, 1, 0, 0x01ffa100, 0x00001001, 2, 0,
            0x0dffeffe, 0x0c001001, 3, 0)


class UpdateError(ValueError):
    def __init__(self, message, *, write_may_have_started=False):
        super().__init__(message)
        self.write_may_have_started = write_may_have_started
        self.status = ('UNKNOWN_STOP_NO_RETRY_NO_RESET' if write_may_have_started
                       else 'PRECHECK_FAILED_NO_WRITE')


def need(condition, message):
    if not condition:
        raise UpdateError(message)


def sha(data):
    return hashlib.sha256(data).hexdigest()


def regular_bytes(path, limit):
    path = Path(path).absolute()
    for part in (path, *path.parents):
        s = part.lstat()
        need(not part.is_symlink() and not getattr(s, 'st_file_attributes', 0) & 0x400,
             'Symlink/reparse paths are not accepted')
    before = path.stat()
    need(stat.S_ISREG(before.st_mode) and 0 < before.st_size <= limit, 'File size/type')
    with path.open('rb') as f:
        data = f.read(limit + 1)
    after = path.stat()
    need(len(data) == before.st_size == after.st_size and
         before.st_mtime_ns == after.st_mtime_ns, 'File changed during verification')
    return data


@dataclass(frozen=True)
class DeviceSnapshot:
    serial: str
    sys_words: tuple[int, ...]
    partition_words: tuple[int, ...]
    otp_rows: tuple[tuple[int, int], ...]
    key_hashes: tuple[str, ...]
    rollback_floor: int


@dataclass(frozen=True)
class VerifiedPackage:
    directory: Path
    image_digest: str
    uf2: bytes
    pages: tuple[tuple[int, bytes], ...]


@dataclass(frozen=True)
class Preparation:
    release: str
    device_serial: str
    confirmation_text: str
    rollback_epoch: int
    image_digest: str
    uf2_sha256: str
    flash_start: int
    flash_end: int
    details: str
    package: VerifiedPackage
    snapshot: DeviceSnapshot


@dataclass(frozen=True)
class UpdateResult:
    status: str
    device_serial: str
    release: str
    rollback_epoch: int
    readback_sha256: str
    journal_path: str


def verify_package(directory):
    """Accept the genuine signed UF2 with a locally pinned canonical RC5 image."""
    try:
        need(len(APPROVED_IMAGE_DIGESTS) == 1 and all(re.fullmatch('[0-9a-f]{64}', value) for value in APPROVED_IMAGE_DIGESTS),
             'Exactly one reviewed RC5 canonical image digest must be pinned')
        directory = Path(directory).absolute()
        uf2 = regular_bytes(directory / FIRMWARE_NAME, 4*1024*1024)
        verified = signed_image.verify_uf2(uf2)
        need(verified['independent_image_digest'] in APPROVED_IMAGE_DIGESTS,
             'Valid signature, but the authenticated runtime image is not the approved RC5 build')
        pages = verified['pages']
        for i,(address,_) in enumerate(pages):
            need(i == 0 or address == pages[i-1][0]+256 or address % 4096 == 0,
                 'UF2 run is not sector aligned')
        return VerifiedPackage(directory,verified['independent_image_digest'],uf2,pages)
    except UpdateError:
        raise
    except Exception as e:
        raise UpdateError('Signed UF2 verification failed: '+str(e)) from e


def validate_target(s):
    need(type(s) is DeviceSnapshot, 'Untrusted target response type')
    need(re.fullmatch('[0-9A-F]{16}',s.serial) is not None and
         s.serial not in ('0000000000000000','FFFFFFFFFFFFFFFF'), 'Invalid device identity')
    w=s.sys_words
    need(len(w)==64 and w[:3]==(11,0x4f,0) and
         f'{w[4]:08X}{w[3]:08X}'==s.serial and w[5]==7 and w[6]==0 and w[7]==0xc00 and
         (w[8]>>8)&255==2 and (w[8]>>16)&255==255 and not any(w[12:]),
         'Device must be the compatible Secure-Boot/debug-locked Legacy board in BOOTSEL')
    need(s.partition_words==PT_WORDS+(0,)*(64-len(PT_WORDS)), 'Resident Legacy PT0 mismatch')
    rows=dict(s.otp_rows)
    need(len(rows)==len(s.otp_rows), 'Duplicate OTP row')
    expected={**{r:0xa00 for r in range(0x48,0x4b)},
              **{r:0xc03 for r in range(0x4b,0x4e)},
              0x55:0,0xf82:0,0xf83:0x1c1c1c,0xf84:0,0xf85:0x1d1d1d}
    counter=set(range(0x4e,0x54))
    need(set(rows)==set(expected)|counter and all(rows[k]==v for k,v in expected.items()),
         'OTP permission/key-valid/debug policy mismatch')
    words=[rows[r] for r in range(0x4e,0x54)]
    need(all(type(v) is int and 0<=v<=0xffffff for v in words), 'OTP counter width')
    need(words[0]==words[1]==words[2] and words[3]==words[4]==words[5]==0,
         'Unsettled or unsupported rollback counter; no automatic repair')
    floor=words[0].bit_length()
    need(type(s.rollback_floor) is int and s.rollback_floor==floor and 1<=floor<=EPOCH,
         'Rollback floor forbids this release')
    # Canonical flags above: slots 0 and 1 valid; 2 and 3 revoked.
    need(len(s.key_hashes)==4 and all(re.fullmatch('[0-9a-f]{64}',v) for v in s.key_hashes),
         'Readable provisioned boot-key hashes required')
    need(signed_image.TRUSTED_KEY_FP in s.key_hashes[:2], 'Device does not trust this signing key')
    return s


def _snap(transport):
    a=validate_target(transport.snapshot())
    b=validate_target(transport.snapshot())
    need(a==b, 'Device state changed during repeated reads')
    return a


def prepare(release_dir, transport):
    package=verify_package(release_dir)  # No USB before complete file authentication.
    try:
        with transport.session():
            state=_snap(transport)
    except UpdateError:
        raise
    except Exception as e:
        raise UpdateError('Device verification unavailable: '+str(e)) from e
    confirmation=f'UPDATE {state.serial} RC5 E11'
    return Preparation(RELEASE,state.serial,confirmation,EPOCH,package.image_digest,sha(package.uf2),
                       START,package.pages[-1][0]+256,
                       'ROM image signature and canonical authenticated RC5 runtime digest verified. Secure Boot and debug lock active.\n'
                       'Resident Legacy PT0 and active boot-key hash verified.\n'
                       f'Current rollback floor E{state.rollback_floor}; target E11.\n'
                       'No automatic restart. A later normal boot may irreversibly raise the rollback floor.',
                       package,state)


def expected_wallet(before,pages):
    need(len(before)==END-START,'Wrong full-wallet readback size')
    result=bytearray(before)
    for address in sorted({a&~4095 for a,_ in pages}):
        need(START<=address and address+4096<=END,'Erase range outside wallet')
        result[address-START:address-START+4096]=bytes(4096)
    for address,data in pages:
        result[address-START:address-START+256]=data
    return bytes(result)


def _durable(path,data):
    with path.open('xb') as f:
        f.write(data);f.flush();os.fsync(f.fileno())


def execute(preparation, explicit_confirmation, transport):
    """Exactly one bounded write; readback failure never returns success.

    An unfinished marker persists across process death. There is deliberately no
    repair, retry, downgrade, reboot, key-import or OTP-programming option.
    """
    need(type(preparation) is Preparation,'A verified preparation is required')
    p=preparation
    need(explicit_confirmation == p.confirmation_text == f'UPDATE {p.device_serial} RC5 E11',
         'Explicit device-bound confirmation required')
    started=False
    marker=None
    try:
        with transport.session():
            package=verify_package(p.package.directory)
            need(package==p.package,'Package changed after preparation')
            state=_snap(transport)
            need(state==p.snapshot and state.serial==p.device_serial,'Target changed after preparation')
            root=Path(transport.journal_root()).absolute()
            root.mkdir(parents=True,exist_ok=True)
            for part in (root,*root.parents):
                need(not part.is_symlink() and not getattr(part.lstat(),'st_file_attributes',0)&0x400,
                     'Unsafe journal path')
            marker=root/(state.serial+'-E11.pending')
            need(not marker.exists(),'An unfinished update requires separate reviewed recovery; no retry')
            directory=root/(time.strftime('%Y%m%dT%H%M%SZ',time.gmtime())+'-'+uuid.uuid4().hex)
            directory.mkdir()
            before=transport.read_wallet(state.serial)
            expected=expected_wallet(before,package.pages)
            _durable(directory/'wallet-before.bin',before)
            _durable(directory/'wallet-expected.bin',expected)
            _durable(directory/FIRMWARE_NAME,package.uf2)
            need(transport.read_wallet(state.serial)==before,'Wallet changed before transfer')
            need(_snap(transport)==state,'Device changed before transfer')
            need(verify_package(package.directory)==package,'Package changed before transfer')
            record={'status':'UNKNOWN_WRITE_PENDING_NO_RESET','device':state.serial,
                    'image_digest':package.image_digest,'uf2_sha256':sha(package.uf2),
                    'before_sha256':sha(before),'expected_sha256':sha(expected),
                    'release':RELEASE,'epoch':EPOCH,'reset_requested':False}
            _durable(directory/'pending.json',(json.dumps(record,sort_keys=True)+'\n').encode())
            _durable(marker,str(directory).encode())
            started=True  # Set before native call: exceptions may occur after partial writing.
            transport.write_verified_package(package,state.serial)
            after=transport.read_wallet(state.serial)
            need(after==expected,'Complete wallet readback differs; do not retry or restart')
            need(_snap(transport)==state,'Security/device state changed during update')
            record.update(status='VERIFIED_NO_RESET',readback_sha256=sha(after))
            _durable(directory/'complete.json',(json.dumps(record,sort_keys=True)+'\n').encode())
            marker.unlink()
            return UpdateResult('VERIFIED_NO_RESET',state.serial,RELEASE,EPOCH,sha(after),str(directory))
    except Exception as e:
        raise UpdateError(str(e),write_may_have_started=started) from e
