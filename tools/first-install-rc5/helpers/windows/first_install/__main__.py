"""Run from helpers/windows with: python -m first_install"""
import argparse
from . import inspect


def main() -> int:
    parser = argparse.ArgumentParser(description='BitNeryvo read-only RP2350 first-install intake / nur lesende Erstaufnahme')
    parser.add_argument('--confirm-reference-module', action='store_true',
                        help='I physically confirmed the intended reference-module hardware profile')
    args = parser.parse_args()
    result = inspect(profile_confirmed=args.confirm_reference_module)
    print(f'{result.status}: {result.message_de}\n{result.message_en}')
    if result.serial:
        print(f'Chip-ID / chip ID: {result.serial}')
    print('Installation / install: gesperrt / blocked')
    return 0 if result.status == 'unprovisioned_security_candidate' else 2


if __name__ == '__main__':
    raise SystemExit(main())
