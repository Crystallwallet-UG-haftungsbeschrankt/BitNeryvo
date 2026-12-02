# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Load the USB clients packaged with the Windows helper."""


def export_backend():
    from .transport import watch_bitneryvo_exports

    return watch_bitneryvo_exports


def sign_backend():
    from .transport import bitneryvo_sign

    return bitneryvo_sign
