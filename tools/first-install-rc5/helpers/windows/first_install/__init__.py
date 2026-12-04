"""Read-only first-install intake for an RP2350 in BOOTSEL.

This module never decides that a wallet is empty or that installation is safe.
Only public ROM system information and the fixed boot-policy/key metadata rows
allowed by update_helper.public_rom_readonly are observed.
"""
from __future__ import annotations

from dataclasses import dataclass
import os
import struct

from update_helper.public_rom_readonly import WinUsbPicoboot, TransportError


# picotool 2.3.1 main.cpp: OTP_CRITICAL_*_BITS, SYS_INFO parsing.
SECURE_BOOT = 0x01
SECURE_DEBUG_DISABLED = 0x02
DEBUG_DISABLED = 0x04
PUBLIC_ROWS = (*range(0x48, 0x54), 0x55, *range(0xf82, 0xf86))
KEY_ROWS = (0x80, 0x90, 0xa0, 0xb0)
# Observed on the separately identified unsigned reference test board and in
# the archived read-only 2026-11-10 snapshot. These are boot-policy defaults,
# not a proof of blank OTP or flash. Do not silently broaden this pattern.
REFERENCE_DEFAULT_ROWS = {**{r: 0 for r in range(0x48, 0x54)}, 0x55: 0,
                          0xf82: 0, 0xf83: 0x040404, 0xf84: 0, 0xf85: 0x040404}
NO_PARTITION_TABLE = (4, 0x31, 0, 0xffffe000, 0xfc078000) + (0,) * 59


@dataclass(frozen=True)
class Snapshot:
    serial: str
    system: tuple[int, ...]
    partitions: tuple[int, ...]
    rows: tuple[tuple[int, int], ...]
    row55_ecc: bytes
    key_hashes: tuple[bytes, ...]


@dataclass(frozen=True)
class Result:
    status: str
    message_de: str
    message_en: str
    serial: str | None = None
    profile_confirmed: bool = False
    installation_allowed: bool = False


def read_snapshot(usb: WinUsbPicoboot) -> Snapshot:
    """Fixed reads only; no caller-provided row, address, path, or command."""
    system = usb.get_info(1, 0x4f)
    partitions = usb.get_info(2, 0x31)
    rows = {}
    for row, count in ((0x48, 12), (0x55, 1), (0xf82, 4)):
        raw = usb._command(0x8c, struct.pack('<HHB', row, count, 0), read_len=count * 4)
        rows.update(zip(range(row, row + count), struct.unpack('<' + 'I' * count, raw)))
    row55_ecc = usb._command(0x8c, struct.pack('<HHB', 0x55, 1, 1), read_len=2)
    keys = tuple(usb._command(0x8c, struct.pack('<HHB', row, 16, 1), read_len=32)
                 for row in KEY_ROWS)
    return Snapshot(f'{system[4]:08X}{system[3]:08X}', tuple(system), tuple(partitions),
                    tuple(sorted(rows.items())), row55_ecc, keys)


def classify(s: Snapshot, *, profile_confirmed: bool = False) -> Result:
    """Conservative public-metadata classification; never an install gate."""
    kwargs = dict(serial=getattr(s, 'serial', None), profile_confirmed=profile_confirmed)
    if not isinstance(s, Snapshot) or len(s.system) != 64 or len(s.partitions) != 64:
        return Result('unknown', 'ROM-Antwort hat ein unbekanntes Format.',
                      'ROM response has an unknown format.', **kwargs)
    w = s.system
    if (w[:3] != (11, 0x4f, 0) or w[5] & ~0x3ffff or
            w[6] != 0 or w[7] == 0 or (w[8] >> 8) & 255 != 2 or
            (w[8] >> 16) & 255 != 255 or any(w[12:]) or
            s.serial != f'{w[4]:08X}{w[3]:08X}' or
            s.serial in ('0000000000000000', 'FFFFFFFFFFFFFFFF')):
        return Result('incompatible', 'USB-/ROM-Typ oder BOOTSEL-Information passt nicht zum RP2350-Profil.',
                      'USB/ROM type or BOOTSEL information does not match the RP2350 profile.', **kwargs)
    rows = dict(s.rows)
    if (len(rows) != len(s.rows) or set(rows) != set(PUBLIC_ROWS) or
            any(type(v) is not int or v < 0 or v > 0xffffffff for v in rows.values()) or
            len(s.row55_ecc) != 2 or len(s.key_hashes) != 4 or
            any(len(key) != 32 for key in s.key_hashes)):
        return Result('unknown', 'Öffentliche Sicherheitsdaten sind unvollständig.',
                      'Public security metadata is incomplete.', **kwargs)
    critical = w[5]
    if critical & SECURE_BOOT:
        return Result('already_secure', 'Secure Boot ist bereits gesetzt. Keine Erstinstallation.',
                      'Secure Boot is already set. No first installation.', **kwargs)
    # A nonzero public policy or key hash means the security state is not virgin.
    if critical or rows != REFERENCE_DEFAULT_ROWS or s.row55_ecc != b'\0\0' or any(any(k) for k in s.key_hashes):
        return Result('partially_set', 'Sicherheitsdaten sind teilweise oder abweichend gesetzt.',
                      'Security metadata is partly set or differs from the virgin candidate.', **kwargs)
    # The partition table is flash-resident. A nonzero table is another signal
    # of prior use, but a zero table cannot prove the rest of flash is empty.
    if s.partitions != NO_PARTITION_TABLE:
        return Result('partially_set', 'Eine Flash-Partitionstabelle ist vorhanden.',
                      'A flash partition table is present.', **kwargs)
    profile = ('Hardwareprofil manuell bestätigt; ' if profile_confirmed else
               'Hardwareprofil muss manuell bestätigt werden; ')
    profile_en = ('Hardware profile manually confirmed; ' if profile_confirmed else
                  'hardware profile requires manual confirmation; ')
    return Result('unprovisioned_security_candidate',
                  profile + 'öffentliche Sicherheitsfelder wirken unprogrammiert. Flash-/Wallet-Leere ist unbekannt.',
                  profile_en + 'public security fields appear unprogrammed. Flash/wallet emptiness is unknown.',
                  **kwargs)


def inspect(*, profile_confirmed: bool = False, usb_factory=WinUsbPicoboot) -> Result:
    """Two independent reads of the same BOOTSEL session, then close only."""
    if os.name != 'nt' and usb_factory is WinUsbPicoboot:
        return Result('unreadable', 'Windows mit WinUSB ist erforderlich.', 'Windows with WinUSB is required.')
    try:
        usb = usb_factory()
    except (OSError, KeyError, TransportError) as exc:
        return Result('unreadable', 'Kein passendes BOOTSEL-Gerät oder WinUSB-Treiber nicht verfügbar.',
                      'No matching BOOTSEL device or WinUSB driver unavailable.')
    try:
        usb.exclusive_access(True)
        first = read_snapshot(usb)
        second = read_snapshot(usb)
        usb.exclusive_access(False)
        if first != second:
            return Result('unknown', 'Öffentliche Daten änderten sich zwischen zwei Lesevorgängen.',
                          'Public metadata changed between two reads.', first.serial)
        return classify(first, profile_confirmed=profile_confirmed)
    except (OSError, ValueError, struct.error, TransportError, IndexError, TypeError):
        return Result('unreadable', 'Öffentliche ROM-Daten konnten nicht vollständig gelesen werden.',
                      'Public ROM metadata could not be read completely.')
    finally:
        usb.close()
