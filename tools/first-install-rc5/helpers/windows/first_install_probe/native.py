# SPDX-License-Identifier: Apache-2.0
# Copyright 2026 Crystallwallet UG (haftungsbeschränkt)
"""Bounded Windows implementation; commands limited to one pinned SRAM image."""
import hashlib
import os
from pathlib import Path
import subprocess
import time

from first_install import read_snapshot
from update_helper.public_rom_readonly import WinUsbPicoboot, interface_path, TransportError
from update_helper.backend_core import regular_bytes
from .core import need, ProbeBlocked, PROBE, PROBE_BYTES, PROBE_SHA256, PICOTOOL_SHA256


class NativeBackend:
    def ready(self):
        need(os.name=='nt','WINDOWS_REQUIRED')
        import serial
        import serial.tools.list_ports
        self.serial=serial
        self.ports=serial.tools.list_ports

    def snapshot(self):
        usb=WinUsbPicoboot()
        try:
            usb.exclusive_access(True)
            first=read_snapshot(usb)
            need(read_snapshot(usb)==first,'UNSTABLE_WINUSB_SESSION')
            usb.exclusive_access(False)
            return first
        finally:
            usb.close()

    def _probe_ports(self):
        return [port for port in self.ports.comports()
                if port.vid==0x2e8a and port.pid==0x0009]

    def require_no_probe_cdc(self):
        need(not self._probe_ports(),'PREEXISTING_OR_AMBIGUOUS_CDC')

    def launch(self,tool,image,chip):
        need(Path(image)==PROBE,'ONLY_BUNDLED_PROBE_ALLOWED')
        need(hashlib.sha256(regular_bytes(tool,8*1024*1024)).hexdigest()==PICOTOOL_SHA256,'PICOTOOL_PIN')
        need(hashlib.sha256(regular_bytes(image,PROBE_BYTES)).hexdigest()==PROBE_SHA256,'PROBE_PIN')
        # No shell, flags, addresses, reset modes or images supplied by callers.
        # Picotool's supported RAM-image load -x path invokes REBOOT2 RAM_IMAGE.
        result=subprocess.run([str(Path(tool).absolute()),'load','-v','-x',str(PROBE),
                               '--ser',chip],cwd=Path(tool).absolute().parent,
                              stdin=subprocess.DEVNULL,stdout=subprocess.PIPE,
                              stderr=subprocess.PIPE,timeout=25,check=False,
                              creationflags=subprocess.CREATE_NO_WINDOW)
        need(result.returncode==0,'PINNED_SRAM_LOAD_FAILED')

    def capture(self,chip):
        deadline=time.monotonic()+40
        port=None
        while time.monotonic()<deadline:
            ports=self._probe_ports()
            if ports:
                need(len(ports)==1,'MULTIPLE_CDC_DEVICES')
                candidate=ports[0]
                need(isinstance(candidate.serial_number,str) and candidate.serial_number.upper()==chip,
                     'CDC_SERIAL_MISMATCH')
                port=candidate
                break
            time.sleep(0.1)
        need(port is not None,'CDC_NOT_RETURNED')
        serial=self.serial.Serial(port=None,baudrate=115200,timeout=0.25,write_timeout=0.25)
        try:
            serial.dtr=False
            serial.rts=False
            serial.port=port.device
            serial.open()
            # Flush before DTR: firmware emits nothing before local DTR readiness.
            serial.reset_input_buffer()
            again=self._probe_ports()
            need(len(again)==1 and again[0].device==port.device and
                 isinstance(again[0].serial_number,str) and again[0].serial_number.upper()==chip,
                 'CDC_CHANGED_DURING_OPEN')
            serial.dtr=True
            data=bytearray()
            deadline=time.monotonic()+12
            while time.monotonic()<deadline:
                chunk=serial.read(256)
                data.extend(chunk)
                need(len(data)<=4096,'CDC_TOO_LARGE')
                lines=bytes(data).split(b'\n')
                need(all(len(line)<=255 for line in lines),'CDC_LINE_TOO_LONG')
                need(len(lines)<=11,'CDC_EXTRA_LINES')
                if len(lines)==11:
                    need(lines[-1]==b'','CDC_TRAILING_DATA')
                    return bytes(data)
            raise ProbeBlocked('CDC_CAPTURE_TIMEOUT')
        finally:
            serial.close()

    def wait_bootsel(self):
        deadline=time.monotonic()+30
        while time.monotonic()<deadline:
            try:
                interface_path()  # Enumeration only, no reset/read/write retry.
            except TransportError:
                time.sleep(0.2)
                continue
            need(not self._probe_ports(),'CDC_STILL_PRESENT')
            return
        raise ProbeBlocked('BOOTSEL_NOT_RETURNED')
