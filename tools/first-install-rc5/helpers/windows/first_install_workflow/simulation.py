"""Memory-only fake device for the factory workflow. Never imports USB tooling."""
from .core import initial_rows, need, otp_operations


class SimulatedDevice:
    def __init__(self):
        self.rows = initial_rows()
        self.sectors = {}
        self.status = dict(chip_id='1122334455667788', model='RP2350-Touch-LCD-3.5',
                           chip_revision=3, rom_revision=4, package=0,
                           flash_size=0x1000000, mode='bootsel', connection_generation=0)
        self.operations = []
        self.boots = 0
        self.fail_at = None
        self.ecc_fault = False
        self.owner = None

    def claim(self, session):
        need(self.owner is None, 'DEVICE_SESSION_ALREADY_CLAIMED')
        self.owner = session

    def public_status(self):
        return self.status.copy()

    def read_public_rows(self):
        return self.rows.copy()

    def read_key_ecc(self):
        values = {row: self.rows[row] & 0xffff for row in range(0x80, 0xc0)}
        if self.ecc_fault:
            values[0x80] ^= 1
        return values

    def is_completely_erased(self):
        return all(data == b'\xff'*4096 for data in self.sectors.values())

    def read_sector(self, address):
        need(address % 4096 == 0 and 0x10000000 <= address < 0x11000000, 'SIM_READ_RANGE')
        return self.sectors.get(address, b'\xff'*4096)

    def write_sector(self, address, data):
        need(address % 4096 == 0 and 0x10000000 <= address < 0x10100000
             and isinstance(data, bytes) and len(data) == 4096, 'SIM_WRITE_RANGE')
        self.sectors[address] = data
        if self.fail_at == 'flash_after_write':
            raise ConnectionError('simulated loss after write')

    def apply_operation(self, operation):
        need(operation in otp_operations(), 'NOT_FIXED_POLICY')
        need((self.rows[operation.row] & ~operation.raw) == 0, 'NON_MONOTONIC')
        self.rows[operation.row] = operation.raw
        self.operations.append(operation)
        if self.fail_at == len(self.operations):
            raise ConnectionError('simulated loss after OTP write')

    def first_boot(self):
        self.boots += 1
        self.status['mode'] = 'simulated_application'
        # A model assumption only, not a measured ROM result or runtime proof.
        for row in (0x4e, 0x4f, 0x50):
            self.rows[row] = (1 << 10) - 1
        if self.fail_at == 'boot_after_request':
            raise ConnectionError('simulated loss after boot request')
