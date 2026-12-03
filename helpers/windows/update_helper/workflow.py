# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""One-shot GUI boundary around the signed release and device checks."""

from __future__ import annotations

from pathlib import Path


class Workflow:
    def __init__(self, backend, transport_factory):
        self.backend = backend
        self.transport_factory = transport_factory
        self.release_dir: Path | None = None
        self.preparation = None
        self.transport = None

    def select_release(self, path: Path) -> None:
        self.release_dir = Path(path)
        self.preparation = None
        self.transport = None

    def prepare(self):
        if self.release_dir is None:
            raise ValueError("Select a signed release directory first")
        self.preparation = None
        self.transport = None
        transport = self.transport_factory()
        preparation = self.backend.prepare(self.release_dir, transport)
        self.transport = transport
        self.preparation = preparation
        return preparation

    def execute(self, confirmation: str):
        preparation = self.preparation
        transport = self.transport
        # Consume the preparation before the first write call. A retry requires
        # fresh artifact and live device checks, regardless of the outcome.
        self.preparation = None
        self.transport = None
        if preparation is None or transport is None:
            raise ValueError("Run artifact and device checks before transfer")
        if confirmation != preparation.confirmation_text:
            raise ValueError("Target confirmation did not match")
        return self.backend.execute(preparation, confirmation, transport)
