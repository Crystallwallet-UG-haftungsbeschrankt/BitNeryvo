"""Explicitly consented SRAM-only compatibility measurement; never flash/OTP."""
from .core import ProbeBlocked, ProbePaths, ProbeResult, RamConsent, run

__all__=['ProbeBlocked','ProbePaths','ProbeResult','RamConsent','run']
