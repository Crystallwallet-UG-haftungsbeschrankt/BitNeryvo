# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
"""Size the desktop windows in the primary monitor's usable area."""

import sys
from tkinter import font


def configure_window(root):
    left = top = 0
    available_width, available_height = root.winfo_screenwidth(), root.winfo_screenheight()
    if sys.platform == "win32":
        import ctypes
        from ctypes.wintypes import RECT

        work = RECT()
        if ctypes.windll.user32.SystemParametersInfoW(0x0030, 0, ctypes.byref(work), 0):
            left, top = work.left, work.top
            available_width, available_height = work.right - left, work.bottom - top

    scale = root.winfo_fpixels("1i") / 96
    width = min(round(1200 * scale), available_width - 24)
    height = min(round(840 * scale), available_height - round(52 * scale))
    x = left + (available_width - width) // 2
    y = top + max(0, (available_height - height - round(32 * scale)) // 2)
    root.geometry(f"{width}x{height}+{x}+{y}")
    root.minsize(min(width, round(740 * scale)), min(height, round(530 * scale)))

    default_font = font.nametofont("TkDefaultFont", root=root)
    size = 12 if width / scale >= 980 and height / scale >= 700 else 10
    if 0 < default_font.cget("size") < size:
        default_font.configure(size=size)
    return max(200, width - round(100 * scale))
