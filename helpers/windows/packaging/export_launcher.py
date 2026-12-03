# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Entry point for the portable Sparrow export desktop application."""

from app.main import desktop_main


if __name__ == "__main__":
    import sys

    if "--self-test" in sys.argv:
        from embit.util import secp256k1

        if secp256k1.ec_pubkey_create.__module__ != "embit.util.py_secp256k1":
            raise SystemExit(2)
    raise SystemExit(desktop_main("export"))
