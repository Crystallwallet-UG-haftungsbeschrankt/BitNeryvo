# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Crystallwallet UG (haftungsbeschränkt)
"""Fail-closed identity stage, bound to the exact RC5 package and SRAM probe."""
from dataclasses import dataclass
from pathlib import Path
import hashlib
import json
import os
import re
import struct
import time
import uuid

from first_install import Snapshot, classify
from first_install_package import verify_set
from update_helper.backend_core import regular_bytes
from .decoder import parse_capture

PROBE_SHA256='42cf8984e278af03e203e4eaf791b8f9e694fc69738732193479c493c45e2aa5'
PICOTOOL_SHA256='cc6024ab4b75279c2079f74cab2a351df75659ecf7e605cc136f0ec14351ca19'
PROBE_BLOCKS=101
PROBE_BYTES=PROBE_BLOCKS*512
PROBE=Path(__file__).resolve().parent/'assets/identity_probe.uf2'


class ProbeBlocked(RuntimeError):
    """Stop without retry, reset, recovery writes or installation authorization."""
    def __init__(self, code, *, ram_may_have_started=False):
        super().__init__(code)
        self.code=code
        self.ram_may_have_started=ram_may_have_started


def need(condition, code):
    if not condition:
        raise ProbeBlocked(code)


@dataclass(frozen=True)
class ProbePaths:
    package_directory: Path
    picotool: Path
    session_directory: Path


@dataclass(frozen=True)
class RamConsent:
    chip: str
    package_fingerprint: str
    probe_sha256: str
    warning_de: str = ('Flüchtige USB-Diagnose auf dem bestätigten neuen Waveshare-Modul starten: '
                       'SRAM laden, in RAM_IMAGE neu starten, öffentliche Flash-/Chipdaten lesen '
                       'und nach BOOTSEL zurückkehren. Kein Flash-/OTP-Schreiben. '
                       'Dies ist keine Freigabe zur Erstinstallation oder zum normalen RC5-Start.')


@dataclass(frozen=True)
class ProbeResult:
    status: str
    chip: str
    jedec: str
    chip_revision: int
    rom_revision: int
    package: int
    package_fingerprint: str
    final_snapshot: Snapshot
    measured_monotonic: float
    probe_sha256: str=PROBE_SHA256
    installation_allowed: bool=False
    flash_emptiness_known: bool=False


def verify_artifacts(paths):
    """All inputs fixed by pins; UF2 may never contain a flash target."""
    plan=verify_set(paths.package_directory)
    binary=regular_bytes(paths.picotool, 8*1024*1024)
    need(hashlib.sha256(binary).hexdigest()==PICOTOOL_SHA256,'PICOTOOL_PIN')
    image=regular_bytes(PROBE,PROBE_BYTES)
    need(hashlib.sha256(image).hexdigest()==PROBE_SHA256 and len(image)==PROBE_BYTES,'PROBE_PIN')
    for i in range(PROBE_BLOCKS):
        header=struct.unpack_from('<8I',image,i*512)
        need(header==(0x0a324655,0x9e5d5157,0x2000,0x20000000+i*256,256,i,PROBE_BLOCKS,0xe48bff59)
             and struct.unpack_from('<I',image,i*512+508)[0]==0x0ab16f30,'SRAM_ONLY_UF2')
    return plan


def candidate(snapshot, chip):
    need(type(snapshot) is Snapshot and snapshot.serial==chip,'CHIP_CHANGED')
    need(classify(snapshot,profile_confirmed=True).status=='unprovisioned_security_candidate',
         'NOT_UNPROVISIONED_SECURITY_CANDIDATE')
    need(snapshot.system[7]==0xc00,'FLASH_DEVICE_CONFIGURATION')


def stable_identity(snapshot):
    # BOOT diagnostic/parameters change during RAM_IMAGE -> BOOTSEL. All stable
    # public identity, policy, partition and key metadata must remain identical.
    return (snapshot.serial,snapshot.system[:8],snapshot.system[12:],
            snapshot.partitions,snapshot.rows,snapshot.row55_ecc,snapshot.key_hashes)


def run(*,profile_confirmed,approved_chip,paths,approve_ram,_backend=None,_verify=None):
    """One attempt. Backend/verification overrides are for isolated unit tests.

    No disk result can be resumed or treated as live qualification. The caller
    must reacquire and verify the same device before any subsequent stage.
    """
    need(profile_confirmed is True,'PHYSICAL_MODEL_NOT_CONFIRMED')
    need(isinstance(approved_chip,str) and re.fullmatch('[0-9A-Fa-f]{16}',approved_chip)
         and approved_chip.upper() not in ('0'*16,'F'*16),'INVALID_CHIP_SELECTION')
    need(type(paths) is ProbePaths and callable(approve_ram),'INVALID_REQUEST')
    chip=approved_chip.upper()
    check=_verify or verify_artifacts
    plan=check(paths)
    if _backend is None:
        from .native import NativeBackend
        _backend=NativeBackend()
    backend=_backend
    backend.ready()  # Import/OS/CDC availability before any RAM execution.
    directory=Path(paths.session_directory).absolute()
    directory.mkdir(parents=True,exist_ok=True)
    for part in (directory,*directory.parents):
        need(not part.is_symlink() and not getattr(part.lstat(),'st_file_attributes',0)&0x400,'SESSION_REPARSE')
    try:
        journal=(directory/'identity-probe-session.jsonl').open('x',encoding='utf-8')
    except FileExistsError:
        raise ProbeBlocked('SESSION_ALREADY_USED') from None
    started=False
    def record(event,**fields):
        journal.write(json.dumps(dict(event=event,package_fingerprint=plan.fingerprint,
                                      probe_sha256=PROBE_SHA256,**fields),sort_keys=True)+'\n')
        journal.flush();os.fsync(journal.fileno())
    try:
        record('READ_ONLY_PREFLIGHT')
        before=backend.snapshot()
        candidate(before,chip)
        need(backend.snapshot()==before,'UNSTABLE_PUBLIC_STATE')
        request=RamConsent(chip,plan.fingerprint,PROBE_SHA256)
        need(approve_ram(request) is True,'RAM_DIAGNOSTIC_NOT_APPROVED')
        need(check(paths)==plan,'SIGNED_PACKAGE_OR_TOOL_CHANGED')
        need(backend.snapshot()==before,'DEVICE_CHANGED_DURING_CONSENT')
        backend.require_no_probe_cdc()
        record('SRAM_LOAD_AND_RAM_IMAGE_UNKNOWN')
        started=True
        backend.launch(Path(paths.picotool),PROBE,chip)
        frame=backend.capture(chip)
        observation=parse_capture(frame)
        record('PUBLIC_CDC_FRAME_PARSED',jedec=observation['jedec'],profile_status=observation['profile_status'])
        # Enumeration waits only; this does not retry failed transport commands.
        backend.wait_bootsel()
        after=backend.snapshot()
        candidate(after,chip)
        need(backend.snapshot()==after,'UNSTABLE_POST_PROBE_STATE')
        need(stable_identity(after)==stable_identity(before),'PUBLIC_STATE_CHANGED')
        need(check(paths)==plan,'PACKAGE_CHANGED_AFTER_PROBE')
        status='compatible_rc5' if observation['profile_ok'] else 'incompatible_flash'
        record('RETURNED_BOOTSEL_'+status.upper())
        return ProbeResult(status,chip,observation['jedec'],observation['chip_revision'],
                           observation['rom_revision'],observation['package'],plan.fingerprint,
                           after,time.monotonic())
    except BaseException as exc:
        try: record('STOP_NO_RETRY_NO_RESET',ram_may_have_started=started)
        except BaseException: pass
        if isinstance(exc,ProbeBlocked) and exc.code=='RAM_DIAGNOSTIC_NOT_APPROVED' and not started:
            # Cancellation performed no RAM write/reset. Preserve the audit
            # record under a unique name and free the harmless attempt marker.
            journal.close()
            (directory/'identity-probe-session.jsonl').rename(
                directory/('identity-probe-cancelled-'+uuid.uuid4().hex+'.jsonl'))
        if isinstance(exc,ProbeBlocked):
            exc.ram_may_have_started=started
            raise
        raise ProbeBlocked('PROBE_FAILED_STOP_NO_RETRY_NO_RESET',ram_may_have_started=started) from None
    finally:
        journal.close()
