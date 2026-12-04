import tkinter as tk
from types import SimpleNamespace
import unittest
from first_install_kit.main import Kit

class GuiTests(unittest.TestCase):
    def test_demo_requires_erase_before_stage_or_otp(self):
        root=tk.Tk();root.withdraw();self.addCleanup(root.destroy)
        ui=Kit(root,async_actions=False)
        ui.risk.set(True);ui.profile.set(True)
        ui.commission=SimpleNamespace(
            qualification=SimpleNamespace(status='compatible_rc5'),
            receipt_path='mock-receipt',close=lambda:None)
        ui.chip='1234567890ABCDEF'
        ui._finish_run('SRAM','qualify','ERASE_REQUIRED')
        self.assertEqual(str(ui.buttons['erase'].cget('state')),'normal')
        self.assertEqual(str(ui.buttons['stage'].cget('state')),'disabled')
        self.assertEqual(str(ui.buttons['activate'].cget('state')),'disabled')
        ui._finish_run('ERASE','erase_factory','QUALIFIED')
        self.assertEqual(str(ui.buttons['stage'].cget('state')),'normal')
        self.assertEqual(str(ui.buttons['activate'].cget('state')),'disabled')
        for language in ('de','en'):
            ui.lang.set(language);ui.render()
            self.assertIn('16 MiB',ui.t('risk'))
            self.assertIn('16 MiB',ui.t('erase'))

    def test_generic_rc5_result_and_bilingual_e11(self):
        root=tk.Tk();root.withdraw();self.addCleanup(root.destroy)
        ui=Kit(root,async_actions=False)
        self.assertEqual(str(ui.buttons['activate'].cget('state')),'disabled')
        for lang in ('de','en'):
            ui.lang.set(lang);ui.render()
            self.assertIn('RC5',ui.t('title'));self.assertIn('E11',ui.t('manual_boot'))
        for status,jedec,expected in (('compatible_rc5','abcdef','QUALIFIED'),('compatible_rc4','204018','blocked'),('incompatible_flash','852018','blocked')):
            ui.commission=SimpleNamespace(qualification=SimpleNamespace(status=status,jedec=jedec),receipt_path=None,close=lambda:None)
            ui._finish_run('SRAM','qualify','QUALIFIED')
            self.assertEqual(ui.phase,expected)
