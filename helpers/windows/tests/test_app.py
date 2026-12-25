# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Headless controller checks: no Tk window and no serial device."""

from __future__ import annotations

import json
from contextlib import nullcontext
from pathlib import Path
import sys
import tempfile
import threading
import time
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from app.controller import Controller
from app.instance import AlreadyRunning, single_instance
from app import main, notice, settings


def wait_until(predicate, timeout=2.0):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        if predicate():
            return
        time.sleep(0.01)
    raise AssertionError("worker did not reach expected state")


class FakeWatcher:
    def __init__(self):
        self.started = threading.Event()
        self.stopped = threading.Event()

    def watch(self, out_dir, *, should_stop):
        self.started.set()
        while not should_stop():
            time.sleep(0.01)
        self.stopped.set()


class FakeSigner:
    def __init__(self):
        self.started = threading.Event()
        self.calls = 0
        self.watcher = None

    def run(self, source, output, *, comports, serial_factory, sleep, should_stop):
        self.calls += 1
        if self.watcher is not None:
            assert self.watcher.stopped.is_set()
        self.started.set()
        assert not should_stop()
        assert source.is_file()
        assert comports() == []
        output.joinpath("SIGNED-VERIFIED.psbt").write_bytes(b"fake signed result")
        return output / "SIGNED-VERIFIED.psbt"


class FakePort:
    def __init__(self):
        self.closed = False

    def close(self):
        self.closed = True

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.close()


class AppTests(unittest.TestCase):
    def test_export_stops_before_sign_and_unique_output_folder(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "unsigned.psbt"
            source.write_bytes(b"fixture")
            watcher = FakeWatcher()
            signer = FakeSigner()
            signer.watcher = watcher
            controller = Controller(root / "out", watcher=watcher, signer=signer,
                                    comports=lambda: [], serial_factory=lambda *a, **kw: FakePort())
            self.assertTrue(controller.start_export())
            self.assertFalse(controller.start_export())
            self.assertTrue(watcher.started.wait(1))
            self.assertTrue(controller.start_sign(source))
            self.assertFalse(controller.start_export())
            self.assertTrue(signer.started.wait(1))
            wait_until(lambda: not controller.signing)
            self.assertTrue(watcher.stopped.is_set())
            self.assertEqual(signer.calls, 1)
            results = list((root / "out" / "Signaturen").glob("*/SIGNED-VERIFIED.psbt"))
            self.assertEqual(len(results), 1)
            self.assertTrue(controller.start_sign(source))
            wait_until(lambda: not controller.signing)
            results = list((root / "out" / "Signaturen").glob("*/SIGNED-VERIFIED.psbt"))
            self.assertEqual(len(results), 2)
            self.assertNotEqual(results[0].parent, results[1].parent)

    def test_cancel_closes_port_and_blocks_new_job_until_old_worker_finishes(self):
        class BlockingSigner:
            started = threading.Event()
            release = threading.Event()
            port = None
            calls = 0

            def run(self, source, output, *, comports, serial_factory, sleep, should_stop):
                self.calls += 1
                with serial_factory("FAKE", 115200, timeout=.2, write_timeout=.2) as port:
                    self.port = port
                    self.started.set()
                    self.release.wait(2)
                    if should_stop():
                        raise RuntimeError("synthetic cancelled")
                    raise AssertionError("test must cancel")

        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            source = root / "unsigned.psbt"
            source.write_bytes(b"fixture")
            signer = BlockingSigner()
            port = FakePort()
            controller = Controller(root / "out", signer=signer, comports=lambda: [],
                                    serial_factory=lambda *a, **kw: port)
            self.assertTrue(controller.start_sign(source))
            self.assertTrue(signer.started.wait(1))
            controller.cancel_sign()
            self.assertFalse(port.closed)  # Only the worker owns the active port.
            self.assertFalse(controller.start_sign(source))
            signer.release.set()
            wait_until(lambda: not controller.signing)
            self.assertTrue(port.closed)
            self.assertIn(("sign", "PC-Vorgang beendet. Gegebenenfalls am Gerät abbrechen."),
                          controller.poll())
            self.assertEqual(signer.calls, 1)
            self.assertEqual(list((root / "out").rglob("SIGNED-VERIFIED.psbt")), [])

    def test_status_only_exposes_export_folder_below_own_root(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            controller = Controller(root / "out")
            export = controller.export_dir / "export-1"
            export.mkdir(parents=True)
            public = export / "sparrow-descriptor.txt"
            public.write_text("public")
            status = controller.export_dir / ".bitneryvo-watch-status.json"
            status.write_text(json.dumps({"state": "waiting_for_unplug",
                                          "last_success": "2026-11-10T00:00:00Z",
                                          "import_path": str(public)}))
            events = controller.poll()
            self.assertIn(("export_folder", str(export.resolve())), events)
            self.assertIn(("last_export", "10.11.2026 00:00"), events)
            outside = root / "outside.txt"
            outside.write_text("other")
            status.write_text(json.dumps({"state": "waiting_for_unplug",
                                          "last_success": "2026-11-10T00:01:00Z",
                                          "import_path": str(outside)}))
            self.assertFalse(any(kind == "export_folder" for kind, _ in controller.poll()))
            status.write_text(json.dumps({"state": []}))
            self.assertEqual(controller.poll(), [])
            status.write_text("{" + "x" * 16385)
            self.assertEqual(controller.poll(), [])

    def test_failed_export_cannot_reopen_previous_result_even_after_unplug(self):
        with tempfile.TemporaryDirectory() as temporary:
            controller = Controller(Path(temporary))
            status = controller.export_dir / ".bitneryvo-watch-status.json"

            def descriptor(name):
                path = controller.export_dir / name / "sparrow-descriptor.txt"
                path.parent.mkdir(parents=True)
                path.write_text("public")
                return path

            def poll(state, path, error=None):
                status.write_text(json.dumps({"state": state, "error_class": error,
                                              "last_success": "2026-11-10T00:00:00Z",
                                              "import_path": str(path)}))
                return controller.poll()

            previous = descriptor("export-1")
            self.assertIn(("export_folder", str(previous.parent)),
                          poll("waiting_for_unplug", previous))
            # A quick failure can skip the receiving state between GUI polls.
            failed = poll("waiting_for_unplug", previous, "private-error-detail")
            self.assertIn("Kein neuer Export", dict(failed)["export"])
            self.assertNotIn("private-error-detail", str(failed))
            for events in (failed, poll("waiting", previous), poll("receiving", previous),
                           poll("stopped", previous)):
                self.assertIn(("clear_export", ""), events)
                self.assertNotIn("export_folder", dict(events))
                self.assertNotIn("last_export", dict(events))
            # Two exports can share a displayed timestamp, but not a folder.
            current = descriptor("export-2")
            for state in ("waiting_for_unplug", "waiting", "stopped"):
                self.assertIn(("export_folder", str(current.parent)), poll(state, current))
            # A new window reading the saved idle status has no current result.
            reopened = Controller(Path(temporary))
            self.assertIn(("clear_export", ""), reopened.poll())
            # A busy GUI may miss the intermediate waiting_for_unplug status.
            for state in ("waiting", "stopped"):
                self.assertIn(("clear_export", ""), poll("receiving", current))
                current = descriptor("export-" + state)
                self.assertIn(("export_folder", str(current.parent)), poll(state, current))

    def test_single_instance_and_settings_are_independent_of_output_root(self):
        with tempfile.TemporaryDirectory() as temporary:
            root = Path(temporary)
            lock = root / "helper.lock"
            with single_instance(lock):
                with self.assertRaises(AlreadyRunning):
                    with single_instance(lock):
                        pass
            with single_instance(lock):
                pass
            self.assertEqual(lock.stat().st_size, 1)
            for _ in range(3):
                with single_instance(lock):
                    pass
            self.assertEqual(lock.stat().st_size, 1)
            lock.write_bytes(b"existing-lock-data")
            with single_instance(lock):
                pass
            self.assertEqual(lock.read_bytes(), b"existing-lock-data")
            setting = root / "settings.json"
            settings.save_output_root(root / "redirected downloads", setting)
            self.assertEqual(settings.load_output_root(setting),
                             (root / "redirected downloads").resolve())
            self.assertEqual(json.loads(setting.read_text())["output_root"],
                             str((root / "redirected downloads").resolve()))

    def test_self_test_is_headless_and_checks_signed_psbt(self):
        with mock.patch.object(main.backend, "export_backend") as watcher, mock.patch.object(
                main, "run_gui", side_effect=AssertionError("GUI must stay closed")):
            self.assertEqual(main.main(["--self-test", "--mode", "sign"]), 0)
            watcher.assert_called_once_with()
            with mock.patch.object(main.backend, "sign_backend") as accepting:
                self.assertEqual(main.main(["--self-test", "--mode", "sign"]), 2)
                accepting.assert_called_once_with()

    def test_watch_flag_is_opt_in_for_export_only(self):
        with tempfile.TemporaryDirectory() as temporary, mock.patch.object(
                main, "single_instance", return_value=nullcontext()), mock.patch.object(
                main, "run_gui") as gui, mock.patch.object(
                main, "show_notice", return_value=True) as consent:
            root = Path(temporary)
            self.assertEqual(main.main(["--mode", "export", "--watch", "--out-root",
                                        str(root)]), 0)
            consent.assert_called_once_with()
            gui.assert_called_once_with("export", root, watch=True, standalone=False)
            gui.reset_mock()
            self.assertEqual(main.main(["--mode", "sign", "--out-root", str(root)]), 0)
            gui.assert_called_once_with("sign", root, watch=False, standalone=False)
            with self.assertRaises(SystemExit):
                main.main(["--mode", "sign", "--watch"])

    def test_denial_blocks_every_user_facing_entrypoint(self):
        with mock.patch.object(main, "single_instance", return_value=nullcontext()), \
                mock.patch.object(main, "show_notice", return_value=False) as consent, \
                mock.patch.object(main, "run_gui") as gui, \
                mock.patch.object(main, "load_output_root") as load:
            for arguments in ([], ["--mode", "sign"], ["--watch"]):
                with self.subTest(arguments=arguments):
                    self.assertEqual(main.main(arguments), 1)
            self.assertEqual(consent.call_count, 3)  # No persisted acknowledgement.
            gui.assert_not_called()
            load.assert_not_called()

    def test_desktop_entries_require_acknowledgement_and_lock_the_mode(self):
        root = Path.cwd()
        for mode in ("export", "sign"):
            with self.subTest(mode=mode), mock.patch.object(
                    main, "single_instance", return_value=nullcontext()), mock.patch.object(
                    main, "run_gui") as gui, mock.patch.object(
                    main, "show_notice", side_effect=[False, True]):
                self.assertEqual(main.desktop_main(mode, ["--out-root", str(root)]), 1)
                gui.assert_not_called()
                self.assertEqual(main.desktop_main(mode, ["--out-root", str(root)]), 0)
                gui.assert_called_once_with(mode, root, watch=False, standalone=True)
                with self.assertRaises(SystemExit):
                    main.desktop_main(mode, ["--mode", "sign"])
                with self.assertRaises(SystemExit):
                    main.desktop_main(mode, ["--watch"])

    def test_notice_copy_covers_both_languages_and_security_limits(self):
        for copy in (notice.NOTICE_DE, notice.NOTICE_EN):
            self.assertIn("Bitcoin", copy)
            self.assertIn("backup" if copy == notice.NOTICE_EN else "Backup", copy)
            self.assertIn("vulnerabilities" if copy == notice.NOTICE_EN else
                          "Sicherheitslücken", copy)
        self.assertIn("gesetzlichen", notice.NOTICE_DE)
        self.assertIn("legal rights", notice.NOTICE_EN)


if __name__ == "__main__":
    unittest.main()
