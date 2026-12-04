"""Supervised LOCAL RC5 commission. No automatic first boot or resume."""
from dataclasses import dataclass
from pathlib import Path
import json
import os
import re
from first_install_package import verify_set
from first_install import NO_PARTITION_TABLE
from first_install_workflow.core import initial_rows
from first_install_activation.core import _check_rows, _execute_qualified_session as activate_session, _confirmation
from first_install_staging.protocol import _execute_qualified_session as stage_session
from .native import CommissionDevice


class CommissionError(RuntimeError):
    def __init__(self, code):
        super().__init__(code)
        self.code = code


def need(condition, code):
    if not condition:
        raise CommissionError(code)


def failure_fields(exc):
    """Record only bounded operation/address diagnostics, never flash data."""
    current = exc
    while current is not None:
        if hasattr(current, 'phase'):
            address = getattr(current, 'address', None)
            return dict(error_code=type(exc).__name__, native_phase=current.phase,
                        flash_address=f'{address:08X}' if address is not None else None,
                        win32_error=getattr(current, 'winerror', None))
        current = current.__cause__
    return dict(error_code=type(exc).__name__)


@dataclass(frozen=True)
class Consent:
    action: str
    chip: str
    package_fingerprint: str
    phrase: str
    warning_de: str


class Commission:
    def __init__(self, package_directory, picotool, session_directory, approved_chip,
                 profile_confirmed, confirm):
        # No device commands or USB enumeration in constructor.
        need(isinstance(approved_chip,str) and re.fullmatch('[0-9A-F]{16}',approved_chip) and
             approved_chip not in ('0'*16,'F'*16), 'EXACT_CHIP_REQUIRED')
        self.package_directory,self.picotool=Path(package_directory),Path(picotool)
        self.session_directory=Path(session_directory)
        self.chip,self.profile_confirmed,self.confirm=approved_chip,profile_confirmed,confirm
        self.plan=verify_set(self.package_directory)
        self.plan_fingerprint=self.plan.fingerprint
        self.status='READY_OFFLINE'
        self.qualification=None
        self.device=None
        self.receipt_path=self.session_directory/(self.chip+'.commission.jsonl')
        self._lock_file=None
        self._mutation_claimed=False

    def _consent(self, action, phrase, warning):
        request=Consent(action,self.chip,self.plan_fingerprint,phrase,warning)
        need(self.confirm(request)==(self.chip,phrase), 'CONSENT_CANCELLED')

    def _record(self, phase, **fields):
        self.session_directory.mkdir(parents=True,exist_ok=True)
        with self.receipt_path.open('a',encoding='utf-8') as out:
            out.write(json.dumps(dict(schema='rc5-commission-v1',phase=phase,chip=self.chip,
                         fingerprint=self.plan_fingerprint,**fields),sort_keys=True)+'\n')
            out.flush()
            os.fsync(out.fileno())

    def _claim_mutation(self):
        # Independent of the chosen report directory: moving receipts cannot
        # accidentally enable another attempt on a potentially partial device.
        if self._mutation_claimed:
            need(self._lock_path().is_file() and
                 self._lock_path().read_text(encoding='ascii') ==
                 self.plan_fingerprint+'\n'+str(self.receipt_path.resolve())+'\n' and
                 not any(path.exists() for path in self._mutation_locks()[1:]),
                 'MUTATION_LOCK_CHANGED')
            return
        need(not any(path.exists() for path in self._mutation_locks()),
             'PREVIOUS_MUTATION_REQUIRES_MANUAL_REVIEW')
        base=self._lock_path().parent
        base.mkdir(parents=True,exist_ok=True)
        self._lock_file=self._lock_path().open('x',encoding='ascii')
        try:
            self._lock_file.write(self.plan_fingerprint+'\n'+str(self.receipt_path.resolve())+'\n')
            self._lock_file.flush()
            os.fsync(self._lock_file.fileno())
        finally:
            self._lock_file.close()
        self._mutation_claimed=True

    def _lock_path(self):
        return Path(os.environ.get('LOCALAPPDATA',str(Path.home()/'.local/share')))/'BitNeryvo'/'FirstInstall-Commission'/(self.chip+'.lock')

    def _mutation_locks(self):
        root = self._lock_path().parent.parent
        return (self._lock_path(), root/'RC4-Commission'/(self.chip+'.lock'),
                root/'RC5-Commission'/(self.chip+'.lock'),
                self.session_directory/(self.chip+'.activation.lock'))

    def _fresh(self):
        try:
            need(verify_set(self.package_directory)==self.plan,'SIGNED_PACKAGE_CHANGED')
            need(self.qualification is not None and self.qualification.status=='compatible_rc5','FLASH_PROFILE_UNQUALIFIED')
            need(self.device is not None and self.device.identity()==self.identity,
                 'EXCLUSIVE_DEVICE_OR_BOOT_STATE_CHANGED')
        except BaseException:
            self.status='STOP_NO_RETRY_NO_RESET'
            self.close()
            raise

    def qualify(self):
        need(self.status=='READY_OFFLINE','PHASE_ORDER')
        need(not any(path.exists() for path in self._mutation_locks()),
             'PREVIOUS_MUTATION_REQUIRES_MANUAL_REVIEW')
        from first_install_probe import run, ProbePaths
        def approve_ram(request):
            self._consent('RAM_PROBE','RUN PINNED SRAM IDENTITY PROBE '+self.chip+' '+self.plan_fingerprint,
                          'Flüchtiger SRAM-Diagnosestart; keine Flash-/OTP-Schreibfreigabe.')
            return True
        try:
            result=run(profile_confirmed=self.profile_confirmed,approved_chip=self.chip,
                       paths=ProbePaths(self.package_directory,self.picotool,self.session_directory),approve_ram=approve_ram)
            # Before full-flash reads, and necessarily before any persistent write.
            need(result.status=='compatible_rc5','INCOMPATIBLE_FLASH_PROFILE')
            need(result.chip==self.chip and result.package_fingerprint==self.plan_fingerprint and
                 (result.chip_revision,result.rom_revision,result.package)==(3,4,0),'PROBE_PROFILE_MISMATCH')
            need(verify_set(self.package_directory)==self.plan,'SIGNED_PACKAGE_CHANGED')
            self.qualification=result
            self.device=CommissionDevice()
            self.device.__enter__()
            self.identity=self.device.identity()
            system,pt=self.identity[2:]
            need(system==tuple(result.final_snapshot.system) and pt==NO_PARTITION_TABLE,
                 'POST_PROBE_PUBLIC_STATE_CHANGED')
            need(f'{system[4]:08X}{system[3]:08X}'==self.chip,'POST_PROBE_CHIP_CHANGED')
            _check_rows(self.device,initial_rows())
            factory,digest=self.device.factory_scan(self.plan)
            need(factory != 'recognizable-bitneryvo',
                 'EXISTING_OR_PARTIAL_BITNERYVO_DO_NOT_ERASE')
            self._fresh()
            self.device.commission_identity=self.identity
            self.factory_class,self.factory_sha256=factory,digest
            self.status='QUALIFIED' if factory == 'blank' else 'ERASE_REQUIRED'
            self._record(self.status,jedec=result.jedec,factory_class=factory,
                         flash_sha256=digest,all_flash_data_may_be_lost=self.status=='ERASE_REQUIRED')
            return self.status
        except BaseException:
            self.status='QUALIFICATION_FAILED'
            self.close()
            raise

    def erase_factory(self):
        need(self.status=='ERASE_REQUIRED','PHASE_ORDER')
        self._fresh()
        phrase=('ERASE ALL 16 MIB '+self.chip+' '+self.plan_fingerprint+' '+self.factory_sha256)
        self._consent('ERASE',phrase,
                      'Unwiderruflich: Löscht alle 16 MiB Flash einschließlich Demo, fremder '
                      'Daten und möglicher Geheimnisse. Die Chip-ID beweist keine Wallet-Leere. '
                      'Dies setzt weder OTP/Debug-Sperren noch E11 und startet keine Firmware.')
        # A cancelled consent writes nothing and leaves the exclusive session
        # open. No mutation lock is created before this separate decision.
        try:
            self._fresh()
            _check_rows(self.device,initial_rows())
            before,digest=self.device.factory_scan(self.plan)
            need(before==self.factory_class and digest==self.factory_sha256,
                 'FLASH_CHANGED_DURING_ERASE_CONSENT')
            self._fresh()
            self._claim_mutation()
            self._record('ERASE_16MIB_MAY_START',previous_class=before,
                         previous_sha256=digest,verified_bytes=0)
            self.device.erase_factory_16mib()
            erased,erased_digest=self.device.factory_scan(self.plan)
            need(erased=='blank','FULL_16MIB_FF_READBACK_MISMATCH')
            _check_rows(self.device,initial_rows())
            self._fresh()
            self._record('ERASE_16MIB_FF_VERIFIED',verified_bytes=16*1024*1024,
                         flash_sha256=erased_digest,otp_changed=False,firmware_booted=False)
            self.factory_class,self.factory_sha256=erased,erased_digest
            self.status='QUALIFIED'
            return self.status
        except BaseException as exc:
            self.status='UNKNOWN_STOP_NO_RETRY_NO_RESET'
            try:
                self._record(self.status,**failure_fields(exc))
            finally:
                self.close()
            raise

    def stage(self):
        need(self.status=='QUALIFIED','PHASE_ORDER')
        self._fresh()
        self._consent('STAGE','STAGE RC5 FIRST MIB '+self.chip+' '+self.plan_fingerprint,
                      'Löscht/programmiert exakt den ersten MiB. Keine OTP-Änderung, kein Firmwarestart.')
        # Cancel above leaves no persistent mutation lock; qualify may be reused.
        try:
            self._fresh()
            _check_rows(self.device,initial_rows())
            self._claim_mutation()
            self._record('STAGE_MAY_START')
            stage_session(self.device,self.package_directory,self.plan,self.identity,lambda *args: True)
            _check_rows(self.device,initial_rows())
            self._fresh()
            # ROM resident PT stays factory/no-table until a future reset. No
            # implicit table refresh/reset: signed table bytes were read back.
            self._record('STAGED_VERIFIED',resident_pt='UNCHANGED_FACTORY_NO_TABLE',verified_bytes=1048576)
            self.status='STAGED_VERIFIED'
            return self.status
        except BaseException as exc:
            self.status='UNKNOWN_STOP_NO_RETRY_NO_RESET'
            try:
                self._record(self.status,**failure_fields(exc))
            finally:
                self.close()
            raise

    def activate(self):
        need(self.status=='STAGED_VERIFIED','PHASE_ORDER')
        self._fresh()
        phrase=_confirmation(self.chip,self.plan_fingerprint)
        self._consent('ACTIVATE',phrase,'Unwiderruflich: Secure-Boot-Schlüssel, OTP-Zähler1 und Sperren. Kein E11-Erststart.')
        try:
            self._fresh()
            self._record('OTP_MAY_START')
            result=activate_session(self.device,self.package_directory,self.session_directory,
                                    lambda chip,text:(self.chip,phrase))
            need(result=='OTP_VERIFIED_NO_RESET','ACTIVATION_RESULT')
            self._record(result,effective_secure_boot_verified=False,first_e11_boot=False)
            self.status=result
            return self.status
        except BaseException as exc:
            self.status='UNKNOWN_STOP_NO_RETRY_NO_RESET'
            try:
                self._record(self.status,**failure_fields(exc))
            finally:
                self.close()
            raise

    def close(self):
        if self.device is not None:
            # Close only: no reset, reconnect, pipe recovery or delayed mutation.
            self.device.close()
            self.device=None
