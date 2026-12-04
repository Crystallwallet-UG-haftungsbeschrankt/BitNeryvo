"""Bilingual GUI orchestration for the reviewed first-install components."""
from __future__ import annotations

import sys
import os
import threading
from pathlib import Path
import tkinter as tk
from tkinter import messagebox, simpledialog, ttk

from first_install import inspect
from first_install_package import verify_set


TEXT = {
 'de': {
  'title': 'BitNeryvo · RC5 Erstinstallation',
  'badge': 'RC5 / E11 · signierte B+C',
  'intro': 'Reihenfolge: B+C prüfen → BOOTSEL-Daten lesen → SRAM-Qualifikation → bei Demo/Inhalt alle 16 MiB gesondert löschen und rücklesen → B+C schreiben → OTP gesondert setzen.',
  'prior': 'Die frische SRAM-Messung prüft die Flash-Eigenschaften für RC5. Eine Herstellerkennung allein bestätigt keine Kompatibilität.',
  'risk': 'Ich verstehe: Eine bestätigte Werkslöschung vernichtet alle 16 MiB Flash-Daten; Flash und OTP verändern das Gerät. Der erste reguläre Start kann E11 unwiderruflich setzen. Die Chip-ID beweist keine Wallet-Leere.',
  'profile': 'Ich habe das physische RP2350-Referenzmodul und die beabsichtigte Platine selbst bestätigt.',
  'verify': '1 · Signierte B+C prüfen', 'read': '2 · Öffentliche Daten lesen',
  'qualify': '3 · SRAM-Qualifikation', 'erase': '4 · Alle 16 MiB löschen',
  'stage': '5 · B+C schreiben und rücklesen',
  'activate': '6 · OTP-Schutz setzen', 'after': 'Schutz nach Neustart prüfen',
  'ready': 'Noch keine Prüfung. Kein Gerät wurde qualifiziert.',
  'need_risk': 'Zuerst Risiko und Hardwareprofil ausdrücklich bestätigen.',
  'package_ok': 'B+C authentisch, feste Plan-ID {fp}. Noch keine Gerätefreigabe.',
  'package_fail': 'Paketprüfung gescheitert: {error}',
  'public': 'Öffentliche BOOTSEL-Daten: {status}; Chip-ID {chip}. {message}',
  'public_fail': 'Keine passende unprovisionierte Sicherheitskandidatin. Keine Aktion freigegeben.',
  'phase': '{phase}: {status}. Chip {chip}. Beleg: {receipt}',
  'failure': '{phase} gestoppt: {error}. Keine automatische Wiederholung.',
  'confirm_title': 'Eigene Bestätigung · {action}',
  'confirm_chip': 'Chip-ID separat exakt eingeben:',
  'confirm_phrase': 'Bestätigungsphrase separat exakt eingeben:',
  'post': 'Nachkontrolle: Rollback-Stufe E{floor}; identische Chip-ID. Kein Neustart wurde ausgelöst.',
  'manual_boot': 'Nach OTP: Gerät nur nach separater Entscheidung kalt starten und Wallet-Menü direkt am Gerät prüfen. Für die spätere öffentliche E11-Nachkontrolle das Gerät selbst wieder in BOOTSEL bringen.',
  'busy': '{phase} läuft. Bitte warten; Gerät und USB-Verbindung nicht verändern.',
  'cancelled': '{phase} vor dem nächsten Schritt abgebrochen. Die Sitzung bleibt für eine bewusste Entscheidung geöffnet.',
  'erase_required': 'Vorinstallierter oder unbekannter Flash-Inhalt: nur nach separater gerätegebundener Bestätigung alle 16 MiB löschen. Vorher kein B+C/OTP.',
  'close_erased': 'Alle 16 MiB wurden gelöscht, B+C aber noch nicht installiert. Schließen beendet die einzige laufende Sitzung; keine automatische Fortsetzung oder Wiederholung. Wirklich schließen?',
  'close_staged': 'Die Flash-Stufe ist abgeschlossen, aber OTP noch nicht. Schließen beendet die laufende Sitzung; keine automatische Fortsetzung oder Wiederholung. Wirklich schließen?',
  'close_busy': 'Eine Geräteaktion läuft. Fenster erst nach ihrem Ergebnis schließen.',
 },
 'en': {
  'title': 'BitNeryvo · RC5 First Installation',
  'badge': 'RC5 / E11 · signed B+C',
  'intro': 'Order: verify B+C → read BOOTSEL metadata → SRAM qualification → separately erase and read back all 16 MiB when demo/data exists → write B+C → separately set OTP.',
  'prior': 'A fresh SRAM measurement checks the flash properties required by RC5. Manufacturer identity alone does not establish compatibility.',
  'risk': 'I understand: an approved factory erase destroys all 16 MiB of flash data; flash and OTP change the device. First normal boot can irreversibly set E11. Chip ID does not prove an empty wallet.',
  'profile': 'I physically confirmed the intended RP2350 reference module and board.',
  'verify': '1 · Verify signed B+C', 'read': '2 · Read public metadata',
  'qualify': '3 · SRAM qualification', 'erase': '4 · Erase all 16 MiB',
  'stage': '5 · Write and read back B+C',
  'activate': '6 · Set OTP protection', 'after': 'Check protection after restart',
  'ready': 'No checks yet. No board has been qualified.',
  'need_risk': 'Accept the risk notice and confirm the hardware profile first.',
  'package_ok': 'B+C authentic, fixed plan ID {fp}. No device authorization yet.',
  'package_fail': 'Package verification failed: {error}',
  'public': 'Public BOOTSEL metadata: {status}; chip ID {chip}. {message}',
  'public_fail': 'No compatible unprovisioned security candidate. Actions remain disabled.',
  'phase': '{phase}: {status}. Chip {chip}. Receipt: {receipt}',
  'failure': '{phase} stopped: {error}. No automatic retry.',
  'confirm_title': 'Separate confirmation · {action}',
  'confirm_chip': 'Type the chip ID separately and exactly:',
  'confirm_phrase': 'Type the confirmation phrase separately and exactly:',
  'post': 'Post-check: rollback floor E{floor}; same chip ID. No restart was triggered.',
  'manual_boot': 'After OTP: decide separately before a cold boot and inspect the wallet menu on the device. For the later public E11 check, return the device to BOOTSEL yourself.',
  'busy': '{phase} is running. Please wait; do not change the device or USB connection.',
  'cancelled': '{phase} cancelled before the next step. The session remains open for a deliberate decision.',
  'erase_required': 'Preloaded or unknown flash content: erase all 16 MiB only after separate device-bound confirmation. B+C/OTP remain blocked.',
  'close_erased': 'All 16 MiB were erased, but B+C is not installed. Closing ends this only live session; no automatic resume or retry. Close anyway?',
  'close_staged': 'Flash staging finished, but OTP has not. Closing ends this live session; there is no automatic resume or retry. Close anyway?',
  'close_busy': 'A device action is running. Close the window after it finishes.',
 },
}


def files_root() -> Path:
    base = Path(sys.executable).resolve().parent if getattr(sys, 'frozen', False) else Path(__file__).resolve().parent
    return base


def receipts_root() -> Path:
    base = os.environ.get('LOCALAPPDATA')
    if not base:
        raise RuntimeError('Windows user data directory unavailable')
    return Path(base) / 'BitNeryvo' / 'FirstInstallLab'


class Kit:
    def __init__(self, root: tk.Tk, base: Path | None = None, commission_factory=None,
                 async_actions: bool = True):
        self.root = root
        self.base = base or files_root()
        self.commission_factory = commission_factory
        self.commission = None
        self.chip = None
        self.plan = None
        self.phase = 'new'
        self.busy = False
        self.async_actions = async_actions
        self.lang = tk.StringVar(master=root, value='de')
        self.risk = tk.BooleanVar(master=root, value=False)
        self.profile = tk.BooleanVar(master=root, value=False)
        root.geometry('1000x720')
        root.minsize(860, 620)
        frame = ttk.Frame(root, padding=22)
        frame.pack(fill='both', expand=True)
        bar = ttk.Frame(frame); bar.pack(anchor='e')
        for language in ('de', 'en'):
            ttk.Radiobutton(bar, text=language.upper(), value=language,
                            variable=self.lang, command=self.render).pack(side='left', padx=4)
        self.badge = ttk.Label(frame, font=('Segoe UI', 11, 'bold')); self.badge.pack(anchor='w')
        self.title = ttk.Label(frame, font=('Segoe UI', 18, 'bold')); self.title.pack(anchor='w', pady=(8, 14))
        self.intro = ttk.Label(frame, wraplength=930, justify='left'); self.intro.pack(anchor='w', pady=(0, 10))
        self.prior = ttk.Label(frame, wraplength=930, foreground='#a21a1a', justify='left'); self.prior.pack(anchor='w', pady=(0, 12))
        self.risk_check = ttk.Checkbutton(frame, variable=self.risk, command=self.gate); self.risk_check.pack(anchor='w', pady=(0, 8))
        self.profile_check = ttk.Checkbutton(frame, variable=self.profile, command=self.gate); self.profile_check.pack(anchor='w', pady=(0, 14))
        row1 = ttk.Frame(frame); row1.pack(anchor='w', pady=(0, 8))
        row2 = ttk.Frame(frame); row2.pack(anchor='w')
        self.buttons = {}
        for key, command, parent in (
            ('verify', self.verify, row1), ('read', self.read_public, row1),
            ('qualify', self.qualify, row1), ('erase', self.erase, row2), ('stage', self.stage, row2),
            ('activate', self.activate, row2), ('after', self.after_boot, row2)):
            button = ttk.Button(parent, command=command)
            button.pack(side='left', padx=(0, 8))
            self.buttons[key] = button
        ttk.Separator(frame).pack(fill='x', pady=20)
        self.status = tk.StringVar(master=root)
        ttk.Label(frame, textvariable=self.status, wraplength=930, justify='left').pack(anchor='w')
        self.manual = ttk.Label(frame, wraplength=930, justify='left')
        self.manual.pack(anchor='w', pady=(20, 0))
        root.protocol('WM_DELETE_WINDOW', self.close)
        self.render()

    def t(self, key):
        return TEXT[self.lang.get()][key]

    def render(self):
        self.root.title(self.t('title'))
        for widget, key in ((self.badge,'badge'),(self.title,'title'),(self.intro,'intro'),
                           (self.prior,'prior'),(self.risk_check,'risk'),
                           (self.profile_check,'profile'),(self.manual,'manual_boot')):
            widget.configure(text=self.t(key))
        for key, button in self.buttons.items():
            button.configure(text=self.t(key))
        if not self.status.get():
            self.status.set(self.t('ready'))
        self.gate()

    def gate(self):
        accepted = self.risk.get() and self.profile.get()
        allowed = {
            'verify': self.commission is None, 'read': accepted and self.plan is not None and self.commission is None,
            'qualify': accepted and self.phase == 'public_candidate',
            'erase': accepted and self.phase == 'ERASE_REQUIRED',
            'stage': accepted and self.phase == 'QUALIFIED',
            'activate': accepted and self.phase == 'STAGED_VERIFIED',
            'after': self.phase == 'OTP_VERIFIED_NO_RESET',
        }
        for key, button in self.buttons.items():
            button.configure(state='normal' if allowed[key] and not self.busy else 'disabled')

    def verify(self):
        if self.busy or self.commission is not None:
            return
        self._stop_session()
        try:
            self.plan = verify_set(self.base / 'inputs')
        except Exception as exc:
            self.plan = None
            self.phase = 'blocked'
            self.status.set(self.t('package_fail').format(error=exc))
        else:
            self.phase = 'package_verified'
            self.status.set(self.t('package_ok').format(fp=self.plan.fingerprint))
        self.gate()

    def read_public(self):
        if self.busy or self.commission is not None:
            return
        if not (self.plan and self.risk.get() and self.profile.get()):
            self.status.set(self.t('need_risk')); return
        result = inspect(profile_confirmed=True)
        self.chip = result.serial if result.status == 'unprovisioned_security_candidate' else None
        self.phase = 'public_candidate' if self.chip else 'blocked'
        self.status.set(self.t('public').format(status=result.status, chip=result.serial or '–',
            message=result.message_de if self.lang.get() == 'de' else result.message_en))
        if self.phase == 'blocked':
            self.status.set(self.status.get() + '\n' + self.t('public_fail'))
        self.gate()

    def _confirm(self, consent):
        if threading.current_thread() is not threading.main_thread():
            ready = threading.Event()
            answer = []
            def show():
                try:
                    answer.append(self._confirm_dialog(consent))
                finally:
                    ready.set()
            self.root.after(0, show)
            ready.wait()
            return answer[0] if answer else ('', '')
        return self._confirm_dialog(consent)

    def _confirm_dialog(self, consent):
        title = self.t('confirm_title').format(action=consent.action)
        warnings_en = {
            'RAM_PROBE': 'Volatile SRAM diagnostic restart and public chip/flash observation. No flash or OTP write authorization.',
            'ERASE': 'Irreversible factory erase of all 16 MiB flash, including demo, other data and possible secrets. Chip ID does not prove an empty wallet. No OTP/debug/E11 activation or firmware boot.',
            'STAGE': 'Erase and program exactly the first MiB, then read it back. No OTP change and no firmware boot.',
            'ACTIVATE': 'Irreversible Secure Boot key, OTP rollback floor E1 and debug locks. No E11 first boot.',
        }
        warning = consent.warning_de if self.lang.get() == 'de' else warnings_en.get(consent.action, consent.warning_de)
        messagebox.showwarning(title, warning + '\n\n' + self.t('prior'), parent=self.root)
        chip = simpledialog.askstring(title, self.t('confirm_chip'), parent=self.root)
        if chip is None:
            return '', ''
        phrase = simpledialog.askstring(title, self.t('confirm_phrase') + '\n' + consent.phrase,
                                         parent=self.root)
        return chip or '', phrase or ''

    def _new_commission(self):
        if self.commission_factory is None:
            from first_install_commission import Commission
            self.commission_factory = Commission
        return self.commission_factory(
            package_directory=self.base / 'inputs', picotool=self.base / 'native' / 'picotool.exe',
            session_directory=receipts_root(), approved_chip=self.chip,
            profile_confirmed=True, confirm=self._confirm)

    def _finish_run(self, phase, method, value=None, error=None):
        try:
            if error is not None:
                raise error
            if value not in ('ERASE_REQUIRED', 'QUALIFIED', 'STAGED_VERIFIED', 'OTP_VERIFIED_NO_RESET'):
                raise RuntimeError('Unexpected commission status')
            if method == 'qualify' and getattr(self.commission.qualification, 'status', None) != 'compatible_rc5':
                raise RuntimeError('Connected flash has no positive RC5 compatibility result')
            self.phase = value
            receipt = getattr(self.commission, 'receipt_path', None)
            self.status.set(self.t('phase').format(phase=phase, status=value,
                                                 chip=self.chip, receipt=receipt or '–'))
            if value == 'ERASE_REQUIRED':
                self.status.set(self.status.get() + '\n' + self.t('erase_required'))
            if value == 'OTP_VERIFIED_NO_RESET':
                self._stop_session()
        except Exception as exc:
            if (getattr(exc, 'code', None) == 'CONSENT_CANCELLED' and
                    method in ('erase_factory', 'stage', 'activate') and self.commission is not None):
                self.status.set(self.t('cancelled').format(phase=phase))
            else:
                self.phase = 'blocked'
                self.status.set(self.t('failure').format(phase=phase, error=exc))
                self._stop_session()
        self.busy = False
        self.gate()

    def _run(self, phase, method):
        self.busy = True
        self.status.set(self.t('busy').format(phase=phase))
        self.gate()
        def work():
            try:
                value = getattr(self.commission, method)()
                error = None
            except Exception as exc:
                value, error = None, exc
            if self.async_actions:
                self.root.after(0, lambda: self._finish_run(phase, method, value, error))
            else:
                self._finish_run(phase, method, value, error)
        if self.async_actions:
            threading.Thread(target=work, daemon=True).start()
        else:
            work()

    def qualify(self):
        if self.busy or self.phase != 'public_candidate' or not self.chip or not self.risk.get() or not self.profile.get():
            self.status.set(self.t('need_risk')); return
        try:
            self.commission = self._new_commission()
        except Exception as exc:
            self.phase = 'blocked'; self.status.set(self.t('failure').format(phase='SRAM', error=exc)); self.gate(); return
        self._run('SRAM', 'qualify')

    def stage(self):
        if self.busy or self.phase != 'QUALIFIED' or self.commission is None:
            return
        self._run('FLASH', 'stage')

    def erase(self):
        if self.busy or self.phase != 'ERASE_REQUIRED' or self.commission is None:
            return
        self._run('ERASE 16 MiB', 'erase_factory')

    def activate(self):
        if self.busy or self.phase != 'STAGED_VERIFIED' or self.commission is None:
            return
        self._run('OTP', 'activate')

    def after_boot(self):
        if self.busy or self.phase != 'OTP_VERIFIED_NO_RESET' or not self.chip:
            return
        typed = simpledialog.askstring(self.t('after'), self.t('confirm_chip'), parent=self.root)
        if typed != self.chip:
            self.status.set(self.t('failure').format(phase='E11', error='Chip-ID mismatch'))
            return
        try:
            from first_install.acceptance import verify_protection
            floor = verify_protection(self.chip, 'first_boot')
            self.status.set(self.t('post').format(floor=floor))
        except Exception as exc:
            self.status.set(self.t('failure').format(phase='E11', error=exc))

    def _stop_session(self):
        if self.commission is not None:
            self.commission.close()
            self.commission = None

    def close(self):
        if self.busy:
            messagebox.showinfo(self.t('title'), self.t('close_busy'), parent=self.root)
            return
        if self.commission is not None and getattr(self.commission, '_mutation_claimed', False) and not messagebox.askyesno(
                self.t('title'), self.t('close_staged') if self.phase == 'STAGED_VERIFIED' else self.t('close_erased'), parent=self.root):
            return
        self._stop_session()
        self.root.destroy()


def main(argv=None):
    argv = sys.argv[1:] if argv is None else argv
    if argv == ['--self-test']:
        plan = verify_set(files_root() / 'inputs')
        from first_install_probe import ProbePaths
        from first_install_probe.core import verify_artifacts
        verified = verify_artifacts(ProbePaths(files_root() / 'inputs',
            files_root() / 'native' / 'picotool.exe', files_root() / 'receipts'))
        assert verified.fingerprint == plan.fingerprint
        root = tk.Tk(); root.withdraw()
        try:
            ui = Kit(root, async_actions=False)
            ui.verify()
            assert ui.plan.fingerprint == plan.fingerprint
            assert str(ui.buttons['activate'].cget('state')) == 'disabled'
            ui.lang.set('en'); ui.render()
            assert 'B+C' in ui.t('stage') and '16 MiB' in ui.t('erase')
        finally:
            ui.close()
        return 0
    if argv:
        raise SystemExit('Unknown argument')
    root = tk.Tk(); Kit(root); root.mainloop()
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
