# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Entry point for the read-only firmware update check desktop app."""

from update_helper.main import main


if __name__ == "__main__":
    raise SystemExit(main())
