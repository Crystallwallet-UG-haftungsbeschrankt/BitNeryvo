# SPDX-License-Identifier: Apache-2.0
"""Offline-only workflow and native-boundary tests; no device commands."""
from dataclasses import dataclass, replace
from pathlib import Path
from types import SimpleNamespace
import hashlib
import tempfile
import unittest
from unittest.mock import patch

from first_install import Snapshot, NO_PARTITION_TABLE, REFERENCE_DEFAULT_ROWS
from .core import (run, ProbePaths, ProbeBlocked, PROBE, PROBE_SHA256,
                   verify_artifacts, stable_identity)
from .decoder import TOKEN, parse_capture
from .native import NativeBackend


def snapshot():
    words=[0]*64
    words[:9]=[11,0x4f,0,0x12345678,0x9abcdef0,0,0,0xc00,0xffff02fe]
    return Snapshot('9ABCDEF012345678',tuple(words),NO_PARTITION_TABLE,
                    tuple(sorted(REFERENCE_DEFAULT_ROWS.items())),b'\0\0',(b'\0'*32,)*4)


def frame(jedec='204018', profile='status=0 capacity=16777216 page=256 sector=4096 pp_us=2400 erase_us=240000'):
    return (f'BN_JEDEC_PROBE1 BEGIN nonce={TOKEN}\nSTATUS phase=40 code=0\n'
            'STATE chip=00000003 rom=00000004 package=00000000 critical=00000000 accesskeys=00000001 watchdog_entry=40000000\n'
            'BOOT reason=00000001 word=00ff0300 diagnostic=00000000 param0=20000000 param1=00082000 timer_ctrl=40989680\n'
            'STATUS phase=41 code=0\nSTATUS phase=50 code=0\nSTATUS phase=57 code=0\n'
            f'IDENTITY jedec={jedec} chip=3 rom=4 package=0 nonce={TOKEN}\n'
            f'PROFILE {profile}\n'
            f'BN_JEDEC_PROBE1 RESULT PASS bytes=3 nonce={TOKEN}\n').encode()


@dataclass(frozen=True)
class Plan:
    fingerprint: str='a'*64


class FakeBackend:
    def __init__(self):
        self.state=snapshot();self.calls=[];self.data=frame();self.fail=None
        self.states=[]
    def ready(self): self.calls.append('ready')
    def snapshot(self):
        self.calls.append('snapshot')
        return self.states.pop(0) if self.states else self.state
    def require_no_probe_cdc(self): self.calls.append('no_cdc')
    def launch(self,*args):
        self.calls.append('launch')
        if self.fail=='launch':raise OSError('simulated unknown')
    def capture(self,chip):
        self.calls.append('capture')
        return self.data
    def wait_bootsel(self):
        self.calls.append('wait')
        if self.fail=='return':raise OSError('simulated no return')


class ProbeTests(unittest.TestCase):
    def setUp(self):
        self.tmp=tempfile.TemporaryDirectory();self.addCleanup(self.tmp.cleanup)
        self.paths=ProbePaths(Path(self.tmp.name),Path(self.tmp.name)/'tool',Path(self.tmp.name)/'session')
        self.backend=FakeBackend();self.plan=Plan()
    def go(self,**changes):
        args=dict(profile_confirmed=True,approved_chip=snapshot().serial,paths=self.paths,
                  approve_ram=lambda consent:True,_backend=self.backend,_verify=lambda paths:self.plan)
        args.update(changes)
        return run(**args)
    def test_supported_and_always_no_install_authorization(self):
        result=self.go()
        self.assertEqual(result.status,'compatible_rc5')
        self.assertEqual(result.final_snapshot,snapshot())
        self.assertFalse(result.installation_allowed)
        self.assertFalse(result.flash_emptiness_known)
        self.assertEqual(self.backend.calls.count('launch'),1)
    def test_puya_returns_compatible_and_still_verifies_bootsel(self):
        self.backend.data=frame('852018')
        result=self.go()
        self.assertEqual(result.status,'compatible_rc5')
        self.assertEqual(result.jedec,'852018')
        self.assertIn('wait',self.backend.calls)
    def test_new_vendor_with_acceptable_capabilities(self):
        self.backend.data=frame('aabb18')
        self.assertEqual(self.go().status, 'compatible_rc5')

    def test_insufficient_evidence_blocks_a_previously_known_vendor(self):
        self.backend.data=frame('204018','status=11 capacity=0 page=0 sector=0 pp_us=0 erase_us=0')
        self.assertEqual(self.go().status, 'incompatible_flash')

    def test_inconsistent_profile_cannot_authorize(self):
        for before, after in ((b'page=256',b'page=0'), (b'capacity=16777216', b'capacity=1'),
                              (b'erase_us=240000', b'erase_us=1900001'),(b'status=0', b'status=11')):
            with self.subTest(after=after), self.assertRaises(ValueError):
                parse_capture(frame().replace(before,after))

    def test_no_consent_no_launch(self):
        with self.assertRaisesRegex(ProbeBlocked,'NOT_APPROVED'):
            self.go(approve_ram=lambda _:False)
        self.assertNotIn('launch',self.backend.calls)
        self.assertFalse((self.paths.session_directory/'identity-probe-session.jsonl').exists())
        self.assertEqual(self.go().status,'compatible_rc5')
    def test_model_and_chip_required_before_backend(self):
        for kwargs in [dict(profile_confirmed=False),dict(approved_chip='')]:
            with self.assertRaises(ProbeBlocked):self.go(**kwargs)
        self.assertEqual(self.backend.calls,[])
    def test_secure_or_selected_other_chip_rejected(self):
        words=list(self.backend.state.system);words[5]=7
        self.backend.state=replace(self.backend.state,system=tuple(words))
        with self.assertRaisesRegex(ProbeBlocked,'NOT_UNPROVISIONED'):
            self.go()
        self.assertNotIn('launch',self.backend.calls)
    def test_device_changed_during_consent(self):
        def consent(_):
            self.backend.state=replace(self.backend.state,serial='1234567812345678')
            return True
        with self.assertRaisesRegex(ProbeBlocked,'DEVICE_CHANGED'):
            self.go(approve_ram=consent)
        self.assertNotIn('launch',self.backend.calls)
    def test_artifact_changed_during_consent(self):
        def consent(_):self.plan=Plan('b'*64);return True
        with self.assertRaisesRegex(ProbeBlocked,'PACKAGE_OR_TOOL_CHANGED'):
            self.go(approve_ram=consent)
        self.assertNotIn('launch',self.backend.calls)
    def test_public_metadata_changed_after_probe(self):
        after=snapshot();words=list(after.system);words[7]=0xd00
        self.backend.states=[snapshot()]*3+[replace(after,system=tuple(words))]
        with self.assertRaisesRegex(ProbeBlocked,'FLASH_DEVICE_CONFIGURATION') as caught:self.go()
        self.assertTrue(caught.exception.ram_may_have_started)
    def test_expected_boot_diagnostic_change_is_allowed(self):
        after=snapshot();words=list(after.system);words[8]=0x00ff0200;words[9:12]=[1,2,3]
        after=replace(after,system=tuple(words))
        self.backend.states=[snapshot()]*3+[after,after]
        self.assertEqual(self.go().status,'compatible_rc5')
        self.assertEqual(stable_identity(after),stable_identity(snapshot()))
    def test_launch_failure_no_retry_even_new_call(self):
        self.backend.fail='launch'
        with self.assertRaises(ProbeBlocked) as caught:self.go()
        self.assertTrue(caught.exception.ram_may_have_started)
        with self.assertRaisesRegex(ProbeBlocked,'SESSION_ALREADY_USED'):self.go()
        self.assertEqual(self.backend.calls.count('launch'),1)
    def test_bad_marker_fails_and_no_reset_or_recovery(self):
        self.backend.data=self.backend.data.replace(TOKEN.encode(),b'0'*32)
        with self.assertRaises(ProbeBlocked):self.go()
        self.assertNotIn('wait',self.backend.calls)
        self.assertEqual(self.backend.calls.count('launch'),1)
    def test_missing_bootsel_fails(self):
        self.backend.fail='return'
        with self.assertRaises(ProbeBlocked):self.go()
    def test_journal_failure_prevents_ram_launch(self):
        with patch('first_install_probe.core.os.fsync',side_effect=OSError('disk failure')):
            with self.assertRaises(ProbeBlocked):self.go()
        self.assertNotIn('launch',self.backend.calls)
    def test_bundled_probe_pin_and_sram_layout(self):
        self.assertEqual(hashlib.sha256(PROBE.read_bytes()).hexdigest(),PROBE_SHA256)
        # Released native reader is read, never executed by this test.
        root=Path(__file__).resolve().parents[3]
        tool=root/'native-kit/picotool-reader.exe'
        self.assertTrue(tool.is_file(), 'bundled released native reader missing')
        with patch('first_install_probe.core.verify_set',return_value=self.plan):
            self.assertEqual(verify_artifacts(replace(self.paths,picotool=tool)),self.plan)
    def test_native_launch_exact_command_never_executes(self):
        root=Path(__file__).resolve().parents[3]
        tool=root/'native-kit/picotool-reader.exe'
        self.assertTrue(tool.is_file(), 'bundled released native reader missing')
        with patch('first_install_probe.native.subprocess.run',return_value=SimpleNamespace(returncode=0)) as invoked:
            NativeBackend().launch(tool,PROBE,snapshot().serial)
        self.assertEqual(invoked.call_args.args[0],[str(tool.absolute()),'load','-v','-x',str(PROBE),'--ser',snapshot().serial])
        self.assertNotIn('shell',invoked.call_args.kwargs)
        self.assertEqual(invoked.call_args.kwargs['timeout'],25)


class CdcTests(unittest.TestCase):
    def test_bounded_read_exact_serial_and_no_cdc_writes(self):
        class FakeSerial:
            def __init__(self,**kw):self.remaining=frame();self.is_open=False
            def open(self):self.is_open=True
            def reset_input_buffer(self):pass
            def close(self):self.is_open=False
            def read(self,count):
                result=self.remaining[:count];self.remaining=self.remaining[count:];return result
        port=SimpleNamespace(vid=0x2e8a,pid=9,serial_number=snapshot().serial,device='COM999')
        backend=NativeBackend();backend.serial=SimpleNamespace(Serial=FakeSerial)
        backend.ports=SimpleNamespace(comports=lambda:[port])
        self.assertEqual(backend.capture(snapshot().serial),frame())
        port.serial_number='0011223344556677'
        with self.assertRaisesRegex(ProbeBlocked,'CDC_SERIAL_MISMATCH'):
            backend.capture(snapshot().serial)
    def test_preexisting_cdc_is_rejected(self):
        backend=NativeBackend()
        backend.ports=SimpleNamespace(comports=lambda:[SimpleNamespace(vid=0x2e8a,pid=9)])
        with self.assertRaisesRegex(ProbeBlocked,'PREEXISTING'):
            backend.require_no_probe_cdc()


if __name__=='__main__':unittest.main()
