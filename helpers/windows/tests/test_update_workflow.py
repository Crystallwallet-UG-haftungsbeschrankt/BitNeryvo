# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Positive and negative GUI-to-backend boundary tests; no USB access."""

from pathlib import Path
import sys
from types import SimpleNamespace
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from update_helper.workflow import Workflow


class Backend:
    def __init__(self):
        self.calls = []
        self.fail_prepare = False
        self.fail_execute = False

    def prepare(self, release_dir, transport):
        self.calls.append(("prepare", release_dir, transport))
        if self.fail_prepare:
            raise RuntimeError("untrusted release or device")
        return SimpleNamespace(confirmation_text="DEVICE-ABC-TRANSFER")

    def execute(self, preparation, confirmation, transport):
        self.calls.append(("execute", preparation, confirmation, transport))
        if self.fail_execute:
            raise RuntimeError("readback unknown")
        return SimpleNamespace(status="VERIFIED")


class WorkflowTests(unittest.TestCase):
    def setUp(self):
        self.backend = Backend()
        self.transports = []

        def transport_factory():
            handle = object()
            self.transports.append(handle)
            return handle

        self.flow = Workflow(self.backend, transport_factory)

    def test_positive_mock_requires_prepare_and_exact_confirmation(self):
        self.flow.select_release(Path("synthetic-release"))
        self.assertEqual(self.transports, [])
        prepared = self.flow.prepare()
        result = self.flow.execute(prepared.confirmation_text)
        self.assertEqual(result.status, "VERIFIED")
        self.assertIs(self.backend.calls[0][2], self.backend.calls[1][3])
        with self.assertRaises(ValueError):
            self.flow.execute(prepared.confirmation_text)

    def test_missing_or_changed_target_blocks_and_consumes_preparation(self):
        with self.assertRaises(ValueError):
            self.flow.prepare()
        self.flow.select_release(Path("synthetic-release"))
        prepared = self.flow.prepare()
        with self.assertRaises(ValueError):
            self.flow.execute("wrong target")
        self.assertEqual(len([c for c in self.backend.calls if c[0] == "execute"]), 0)
        with self.assertRaises(ValueError):
            self.flow.execute(prepared.confirmation_text)

    def test_backend_failures_never_reuse_preparation(self):
        self.flow.select_release(Path("synthetic-release"))
        self.backend.fail_prepare = True
        with self.assertRaises(RuntimeError):
            self.flow.prepare()
        self.assertIsNone(self.flow.preparation)
        self.backend.fail_prepare = False
        prepared = self.flow.prepare()
        self.backend.fail_execute = True
        with self.assertRaises(RuntimeError):
            self.flow.execute(prepared.confirmation_text)
        self.assertIsNone(self.flow.preparation)

    def test_new_release_invalidates_old_preparation(self):
        self.flow.select_release(Path("release-a"))
        prepared = self.flow.prepare()
        self.flow.select_release(Path("release-b"))
        with self.assertRaises(ValueError):
            self.flow.execute(prepared.confirmation_text)


if __name__ == "__main__":
    unittest.main()
