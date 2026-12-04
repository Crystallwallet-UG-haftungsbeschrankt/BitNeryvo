"""Mock plan and device: orchestration only, no physical acceptance."""
import os
from pathlib import Path
import struct
import tempfile
import time
import unittest
from unittest.mock import patch
from first_install import Snapshot, NO_PARTITION_TABLE, REFERENCE_DEFAULT_ROWS
from first_install_package import verify_set, InstallPlan
from first_install_probe import ProbeResult
from first_install_workflow.core import initial_rows
from first_install_commission import core

INPUTS=Path('mock-inputs-never-read')
CHIP='1234567890ABCDEF'
SYSTEM=(11,0x4f,0,0x90abcdef,0x12345678,0,0,0xc00,0xff0200,0,0,0)+(0,)*52
SNAPSHOT=Snapshot(CHIP,SYSTEM,NO_PARTITION_TABLE,tuple(REFERENCE_DEFAULT_ROWS.items()),b'\0\0',(bytes(32),)*4)


class Device:
    def __init__(self):
        self.memory=bytearray(b'\xff'*1048576)
        self.rows=initial_rows()
        self.closed=False
        self.writes=0
        self.fail=False
        self.factory='blank'
        self.factory_digest='f'*64
        self.erase_count=0
        self.erase_fail=False
        self.erase_readback_fail=False
        self.swap_after_erase=False
        self.change_scan_after=None
        self.scan_count=0
        self.swapped=False

    def __enter__(self): return self
    def close(self): self.closed=True
    def identity(self): return (1+self.swapped,2,SYSTEM,NO_PARTITION_TABLE)
    def public_rows(self): return self.rows.copy()
    def key_ecc(self): return {r:self.rows[r]&65535 for r in range(0x80,0xc0)}
    def factory_scan(self,plan=None):
        self.scan_count+=1
        if self.change_scan_after == self.scan_count:
            return self.factory,'e'*64
        return self.factory,self.factory_digest
    def erase_factory_16mib(self):
        if self.swapped: raise OSError('device changed')
        self.erase_count+=1
        if self.erase_fail: raise OSError('uncertain fake erase')
        if not self.erase_readback_fail:
            self.factory='blank'
            self.factory_digest='0'*64
        if self.swap_after_erase:
            self.swapped=True
    def read_sector(self,address): return bytes(self.memory[address-0x10000000:address-0x10000000+4096])
    def _send_staging_command(self, command):
        if command.opcode in (3,5):
            self.writes+=1
            address,size=struct.unpack('<II',command.args)
            offset=address-0x10000000
            if self.fail: raise OSError('uncertain fake USB')
            self.memory[offset:offset+size]=b'\xff'*size if command.opcode==3 else command.payload
    def _apply_fixed_operation(self,op):
        self.writes+=1
        self.rows[op.row]=op.raw
        if self.fail: raise OSError('uncertain fake USB')


class Tests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.plan=InstallPlan('a'*64, 'b'*64, 'c'*64, tuple((0x10000000+i*4096, bytes([i])*4096) for i in range(256)))

    def setUp(self):
        for target in ('first_install_commission.core.verify_set', 'first_install_activation.core.verify_set', 'first_install_package.verify_set'):
            p=patch(target, return_value=self.plan);p.start();self.addCleanup(p.stop)
        self.tmp=tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.env=patch.dict(os.environ,{'LOCALAPPDATA':self.tmp.name})
        self.env.start(); self.addCleanup(self.env.stop)
        self.device=Device()
        self.device_patch=patch.object(core,'CommissionDevice',return_value=self.device)
        self.device_factory=self.device_patch.start(); self.addCleanup(self.device_patch.stop)
        self.probe=patch('first_install_probe.run',side_effect=self.probe_result)
        self.probe.start(); self.addCleanup(self.probe.stop)
        self.jedec='204018'
        self.cancel=None
        self.flow=core.Commission(INPUTS,'unused-picotool',Path(self.tmp.name)/'receipts',CHIP,True,self.confirm)

    def confirm(self,consent):
        return ('','') if self.cancel==consent.action else (consent.chip,consent.phrase)

    def probe_result(self,**kwargs):
        return ProbeResult('compatible_rc5' if self.jedec!='000000' else 'incompatible_flash',CHIP,
                           self.jedec,3,4,0,self.plan.fingerprint,SNAPSHOT,time.monotonic())

    def test_mock_plan_full_stage_and_111_OTP_no_boot(self):
        self.assertEqual(self.flow.qualify(),'QUALIFIED')
        self.assertEqual(self.flow.stage(),'STAGED_VERIFIED')
        for address,expected in self.plan.sectors:
            self.assertEqual(self.device.read_sector(address),expected)
        self.assertEqual(self.flow.activate(),'OTP_VERIFIED_NO_RESET')
        self.assertEqual(self.device.writes,256*17+111)
        self.assertTrue(self.flow._lock_path().exists())
        self.assertIn('"first_e11_boot": false',self.flow.receipt_path.read_text())
        self.flow.close()

    def test_negative_profile_stops_before_device_and_full_scan(self):
        self.jedec='000000'
        with self.assertRaisesRegex(core.CommissionError,'INCOMPATIBLE_FLASH_PROFILE'): self.flow.qualify()
        self.device_factory.assert_not_called()
        self.assertIsNone(self.flow.device)
        self.assertEqual(self.device.writes,0)
        self.assertFalse(self.flow._lock_path().exists())

    def test_generic_positive_profile(self):
        for jedec in ('852018', 'abcdef'):
            self.jedec=jedec
            self.flow.status='READY_OFFLINE'
            self.assertEqual(self.flow.qualify(), 'QUALIFIED')
            self.flow.close()

    def test_old_rc4_mutation_lock_blocks(self):
        old=Path(self.tmp.name)/'BitNeryvo'/'RC4-Commission'/(CHIP+'.lock')
        old.parent.mkdir(parents=True);old.write_text('prior uncertain write')
        with self.assertRaisesRegex(core.CommissionError,'PREVIOUS_MUTATION'):
            self.flow.qualify()
        self.device_factory.assert_not_called()

    def test_unknown_flash_requires_separate_erase_before_stage(self):
        self.device.factory='unknown'
        self.assertEqual(self.flow.qualify(),'ERASE_REQUIRED')
        with self.assertRaisesRegex(core.CommissionError,'PHASE_ORDER'): self.flow.stage()
        self.assertEqual(self.device.erase_count,0)
        self.assertEqual(self.device.writes,0)
        self.assertFalse(self.flow._lock_path().exists())
        self.assertEqual(self.flow.erase_factory(),'QUALIFIED')
        self.assertEqual(self.device.erase_count,1)
        self.assertTrue(self.flow._lock_path().exists())
        self.assertEqual(self.flow.stage(),'STAGED_VERIFIED')
        self.assertEqual(self.flow.activate(),'OTP_VERIFIED_NO_RESET')
        self.assertIn('ERASE_16MIB_FF_VERIFIED',self.flow.receipt_path.read_text())

    def test_known_demo_also_requires_explicit_erase(self):
        self.device.factory='known-factory-demo'
        self.assertEqual(self.flow.qualify(),'ERASE_REQUIRED')
        self.assertEqual(self.flow.erase_factory(),'QUALIFIED')

    def test_recognizable_bitneryvo_blocks_even_with_consent(self):
        self.device.factory='recognizable-bitneryvo'
        with self.assertRaisesRegex(core.CommissionError,'EXISTING_OR_PARTIAL_BITNERYVO'):
            self.flow.qualify()
        self.assertEqual(self.device.erase_count,0)
        self.assertFalse(self.flow._lock_path().exists())

    def test_erase_cancel_has_no_write_and_same_live_session_remains(self):
        self.device.factory='unknown';self.flow.qualify();self.cancel='ERASE'
        with self.assertRaisesRegex(core.CommissionError,'CONSENT_CANCELLED'):
            self.flow.erase_factory()
        self.assertEqual(self.flow.status,'ERASE_REQUIRED')
        self.assertEqual(self.device.erase_count,0)
        self.assertFalse(self.flow._lock_path().exists())
        self.cancel=None
        self.assertEqual(self.flow.erase_factory(),'QUALIFIED')

    def test_flash_changed_during_erase_consent_aborts_before_mutation(self):
        self.device.factory='unknown';self.flow.qualify()
        self.device.change_scan_after=2
        with self.assertRaisesRegex(core.CommissionError,'FLASH_CHANGED_DURING_ERASE_CONSENT'):
            self.flow.erase_factory()
        self.assertEqual(self.device.erase_count,0)
        self.assertFalse(self.flow._lock_path().exists())

    def test_uncertain_erase_locks_chip_and_cannot_retry(self):
        self.device.factory='unknown';self.flow.qualify();self.device.erase_fail=True
        with self.assertRaisesRegex(OSError,'uncertain fake erase'):
            self.flow.erase_factory()
        self.assertEqual(self.flow.status,'UNKNOWN_STOP_NO_RETRY_NO_RESET')
        self.assertTrue(self.device.closed)
        self.assertTrue(self.flow._lock_path().exists())
        other=core.Commission(INPUTS,'unused',Path(self.tmp.name)/'other',CHIP,True,self.confirm)
        with self.assertRaisesRegex(core.CommissionError,'PREVIOUS_MUTATION'):
            other.qualify()

    def test_native_erase_diagnostic_is_durable_without_flash_bytes(self):
        self.device.factory='unknown';self.flow.qualify()
        def fail():
            error=OSError('synthetic transfer failure')
            error.phase='ERASE_SECTOR';error.address=0x1000a000;error.winerror=121
            raise error
        self.device.erase_factory_16mib=fail
        with self.assertRaises(OSError):self.flow.erase_factory()
        journal=self.flow.receipt_path.read_text()
        self.assertIn('"native_phase": "ERASE_SECTOR"',journal)
        self.assertIn('"flash_address": "1000A000"',journal)
        self.assertIn('"win32_error": 121',journal)
        self.assertTrue(self.flow._lock_path().exists())

    def test_incomplete_erase_readback_cannot_enable_stage(self):
        self.device.factory='unknown';self.flow.qualify();self.device.erase_readback_fail=True
        with self.assertRaisesRegex(core.CommissionError,'FULL_16MIB_FF_READBACK_MISMATCH'):
            self.flow.erase_factory()
        self.assertEqual(self.flow.status,'UNKNOWN_STOP_NO_RETRY_NO_RESET')
        self.assertTrue(self.flow._lock_path().exists())
        for action in (self.flow.stage,self.flow.activate,self.flow.erase_factory):
            with self.assertRaisesRegex(core.CommissionError,'PHASE_ORDER'):
                action()

    def test_device_changed_before_or_after_erase_blocks(self):
        self.device.factory='unknown';self.flow.qualify();self.device.swapped=True
        with self.assertRaisesRegex(core.CommissionError,'EXCLUSIVE_DEVICE'):
            self.flow.erase_factory()
        self.assertEqual(self.device.erase_count,0)
        self.assertFalse(self.flow._lock_path().exists())
        self.assertTrue(self.device.closed)

        self.flow=core.Commission(INPUTS,'unused',Path(self.tmp.name)/'other',CHIP,True,self.confirm)
        self.device.closed=False;self.device.swapped=False;self.device.swap_after_erase=True
        self.flow.qualify()
        with self.assertRaisesRegex(core.CommissionError,'EXCLUSIVE_DEVICE'):
            self.flow.erase_factory()
        self.assertTrue(self.flow._lock_path().exists())
        self.assertTrue(self.device.closed)
        with self.assertRaisesRegex(core.CommissionError,'PHASE_ORDER'):
            self.flow.stage()

    def test_cancel_stage_then_continue_no_permanent_lock(self):
        self.flow.qualify(); self.cancel='STAGE'
        with self.assertRaisesRegex(core.CommissionError,'CONSENT_CANCELLED'): self.flow.stage()
        self.assertFalse(self.flow._lock_path().exists())
        self.assertEqual(self.flow.status,'QUALIFIED')
        self.cancel=None
        self.flow.stage()
        self.cancel='ACTIVATE'
        with self.assertRaisesRegex(core.CommissionError,'CONSENT_CANCELLED'): self.flow.activate()
        self.assertFalse((self.flow.session_directory/(CHIP+'.activation.lock')).exists())
        self.assertEqual(self.flow.status,'STAGED_VERIFIED')
        self.flow.close()


    def test_stage_uncertain_stops_and_persistent_lock_blocks_new_attempt(self):
        self.flow.qualify(); self.device.fail=True
        with self.assertRaises(Exception): self.flow.stage()
        self.assertEqual(self.flow.status,'UNKNOWN_STOP_NO_RETRY_NO_RESET')
        self.assertTrue(self.device.closed)
        other=core.Commission(INPUTS,'unused',Path(self.tmp.name)/'other',CHIP,True,self.confirm)
        with self.assertRaisesRegex(core.CommissionError,'PREVIOUS_MUTATION'): other.qualify()
        self.assertEqual(self.device.writes,1)

    def test_stage_underlying_native_phase_is_recorded_through_wrapper(self):
        self.flow.qualify()
        def fail(command):
            if command.opcode==3:
                error=OSError('synthetic stage transfer failure')
                error.phase='STAGE_ERASE';error.address=0x10001000;error.winerror=121
                raise error
        self.device._send_staging_command=fail
        with self.assertRaises(Exception):self.flow.stage()
        receipt=self.flow.receipt_path.read_text()
        self.assertIn('"native_phase": "STAGE_ERASE"',receipt)
        self.assertIn('"flash_address": "10001000"',receipt)
        self.assertTrue(self.flow._lock_path().exists())

    def test_device_swap_after_qualification_blocks_stage(self):
        self.flow.qualify();self.device.swapped=True
        with self.assertRaisesRegex(core.CommissionError,'EXCLUSIVE_DEVICE'): self.flow.stage()
        self.assertEqual(self.device.writes,0)
        self.flow.close()


class NativeTests(unittest.TestCase):
    def test_no_get_info_interleaved_between_exit_and_fixed_flash_commands(self):
        import ctypes as C
        from first_install_commission.native import CommissionDevice
        from first_install_staging.protocol import Command
        device=object.__new__(CommissionDevice)
        device.commission_identity=(1,2)
        device.handle,device.connection,device.exclusive=1,C.c_void_p(2),True
        device.token,device._read_mode=0,True
        device.endpoints={'out':3,'in':0x84}
        events=[]
        def identity():
            events.append('identity')
            if events.count('identity')>1:raise AssertionError('GET_INFO after EXIT_XIP')
            return (1,2)
        device.identity=identity
        device._pipe=lambda direction,data: events.append(data[8] if direction=='out' else 'in')
        class Usb:
            def WinUsb_ReadPipe(self,*args):
                args[4]._obj.value=0
                return 1
        device.usb=Usb()
        # Stage must avoid public GET_INFO after its separate pre-write gate.
        device._send_staging_command(Command(6,b''))
        device._send_staging_command(Command(3,struct.pack('<II',0x10000000,4096)))
        device._send_staging_command(Command(5,struct.pack('<II',0x10000000,256),b'A'*256))
        device._send_staging_command(Command(7,b''))
        self.assertNotIn('identity',events)
        events.clear()
        device.erase_factory_16mib()
        self.assertEqual(events.count('identity'),1)
        self.assertEqual(events.count(3),4096)
        self.assertEqual(events[0],'identity')
        self.assertEqual(events[-1],7)
        events.clear();device.handle=9
        with self.assertRaises(Exception):
            device._send_staging_command(Command(3,struct.pack('<II',0x10000000,4096)))
        self.assertEqual(events,[])

    def test_scan_distinguishes_demo_zero_pages_from_recognizable_release(self):
        from first_install_staging.protocol import classify_factory_sectors
        release_sector=b'R'*256+b'\0'*256+b'\xff'*3584
        plan=type('Plan',(),{'sectors':((0x10000000,release_sector),)})()
        def image(first):
            yield first
            yield from (b'\xff'*4096 for _ in range(4095))
        self.assertEqual(classify_factory_sectors(image(b'\0'*4096),plan)[0],'unknown')
        self.assertEqual(classify_factory_sectors(image(release_sector),plan)[0],
                         'recognizable-bitneryvo')
        self.assertEqual(classify_factory_sectors(image(b'BitNeryvo'+b'\xff'*(4096-len(b'BitNeryvo'))),plan)[0],
                         'recognizable-bitneryvo')

    def test_factory_erase_only_fixed_16mib_sectors_and_identity_guard(self):
        import ctypes as C
        from first_install_commission.native import CommissionDevice
        device=object.__new__(CommissionDevice)
        device.commission_identity=(1,2)
        device.identity=lambda:(1,2)
        device.handle,device.connection,device.exclusive=1,C.c_void_p(2),True
        device.token,device._read_mode=0,True
        device.endpoints={'out':3,'in':0x84}
        packets=[];mode=[]
        device._pipe=lambda direction,data: packets.append(data) if direction=='out' else b''
        device._send_staging_command=lambda command: mode.append(command.opcode)
        class Usb:
            def WinUsb_ReadPipe(self,*args):
                args[4]._obj.value=0
                return 1
        device.usb=Usb()
        device.erase_factory_16mib()
        self.assertEqual(mode,[6,7])
        self.assertEqual(len(packets),4096)
        self.assertTrue(all(packet[8]==3 for packet in packets))
        self.assertEqual([struct.unpack_from('<II',p,16) for p in packets],
                         [(a,4096) for a in range(0x10000000,0x11000000,4096)])
        packets.clear();device.identity=lambda:(9,9)
        with self.assertRaises(Exception):device.erase_factory_16mib()
        self.assertEqual(packets,[])

    def test_factory_erase_ack_failure_at_first_middle_last_or_exit(self):
        import ctypes as C
        from first_install_commission.native import CommissionDevice
        for failing in (1,2048,4096,4097):
            with self.subTest(failing=failing):
                device=object.__new__(CommissionDevice)
                device.commission_identity=(1,2)
                device.identity=lambda:(1,2)
                device.handle,device.connection,device.exclusive=1,C.c_void_p(2),True
                device.token,device._read_mode=0,True
                device.endpoints={'out':3,'in':0x84}
                packets=[];mode=[]
                device._pipe=lambda direction,data: packets.append(data) if direction=='out' else b''
                def send_mode(command):
                    mode.append(command.opcode)
                    if command.opcode==7 and failing==4097:
                        raise OSError('ENTER_CMD_XIP failure')
                device._send_staging_command=send_mode
                class Usb:
                    calls=0
                    def WinUsb_ReadPipe(self,*args):
                        self.calls+=1
                        if self.calls==failing:return 0
                        args[4]._obj.value=0
                        return 1
                device.usb=Usb()
                with self.assertRaises(Exception) as failed:device.erase_factory_16mib()
                self.assertEqual(len(packets),min(failing,4096))
                self.assertEqual(mode,[6] if failing<=4096 else [6,7])
                self.assertTrue(all(packet[8]==3 for packet in packets))
                self.assertEqual(failed.exception.phase,
                                 'ERASE_SECTOR' if failing<=4096 else 'ENTER_CMD_XIP')
                self.assertEqual(failed.exception.address,
                                 0x10000000+(failing-1)*4096 if failing<=4096 else None)

    def test_factory_scan_last_sector_non_ff_is_not_blank(self):
        import ctypes as C
        from first_install_commission.native import CommissionDevice
        device=object.__new__(CommissionDevice)
        device.handle,device.connection,device.exclusive=1,C.c_void_p(2),True
        device.token,device._read_mode=0,True
        device.endpoints={'out':3,'in':0x84}
        device.read_sector=lambda address:b'\xff'*4096
        class Usb:
            def WinUsb_WritePipe(self,*args):
                args[4]._obj.value=0
                return 1
        device.usb=Usb()
        reads=[0]
        def pipe(direction,data):
            if direction=='in':
                reads[0]+=1
                return b'\0'+b'\xff'*4095 if reads[0]==4096 else b'\xff'*4096
            return b''
        device._pipe=pipe
        self.assertEqual(device.factory_scan()[0],'unknown')
        self.assertEqual(reads[0],4096)

    def test_native_full_scan_only_fixed_read_commands(self):
        import ctypes as C
        import hashlib
        from first_install_commission.native import CommissionDevice
        device=object.__new__(CommissionDevice)
        device.handle,device.connection,device.exclusive=1,C.c_void_p(2),True
        device.token,device._read_mode=0,True
        device.endpoints={'out':3,'in':0x84}
        packets=[]
        class Usb:
            def WinUsb_WritePipe(self,*args):
                args[4]._obj.value=0
                return 1
        device.usb=Usb()
        def pipe(direction,data):
            if direction=='in': return b'\xff'*data
            packets.append(data)
            return b''
        device._pipe=pipe
        kind,digest=device.factory_scan()
        self.assertEqual(kind,'blank')
        self.assertEqual(digest,hashlib.sha256(b'\xff'*(16*1024*1024)).hexdigest())
        self.assertEqual(len(packets),4097)
        self.assertTrue(all(packet[8]==0x84 for packet in packets))
        addresses=[struct.unpack_from('<II',packet,16) for packet in packets[1:]]
        self.assertEqual(addresses,[(a,4096) for a in range(0x10000000,0x11000000,4096)])

    def test_native_identity_guard_precedes_every_write(self):
        from first_install_commission.native import CommissionDevice
        from first_install_staging.protocol import Command
        device=object.__new__(CommissionDevice)
        device.commission_identity=(1,2)
        device.identity=lambda:(3,4)
        device._pipe=lambda *args: self.fail('Changed identity must not send command')
        for opcode in (3,5):
            with self.assertRaises(Exception):
                device._send_staging_command(Command(opcode,struct.pack('<II',0x10000000,4096)))



if __name__=='__main__': unittest.main()
