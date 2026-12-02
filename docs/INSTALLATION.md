# Installation and Recovery

As of 2 December 2026. There is currently **no approved universal DIY first-time installer for factory-new RP2350 boards**. The documented RC3 update path applies to an already provisioned signed reference device with the matching vendor verification key and Legacy PT0 profile. This description alone does not constitute a public firmware download offering.

## Four Separate Operations

| Operation | Effect and limit |
| --- | --- |
| RAM test | Volatile test on the explicitly identified test board; not evidence that production Secure Boot is enforced |
| Flash update | Writes a checked firmware region matching the device; full readback is required |
| Provisioning | Establishes trust and device configuration; planned and approved separately |
| OTP/rollback change | Permanent; may occur on the first normal boot through the ROM mechanism; cannot be reset |

A firmware product name, version number, and rollback counter are different values. RC3 here means `1.2.3-RC3`; E9 is its rollback target. The separate R5-A/B/recovery profile is not active in the RC3 Legacy build.

## Procedure for a Future Approved Update Path

1. Establish the hardware, device configuration, current firmware version, and recovery/backup prerequisites. Do not send seeds, PINs, or backups, or copy them into public logs.
2. Obtain the official release and its public verification information; check the signature, manifest, hash, and profile. A SHA-256 checksum alone does not confirm origin.
3. Before writing, determine exactly which regions will change. Copying an arbitrary UF2 file to BOOTSEL is not a substitute for this check.
4. Perform the update and read back the intended firmware region in full, comparing it with the expected artifact. Vault/OTP dumps do not belong in public reports.
5. Handle normal startup separately. If startup can increase the OTP rollback level, the consequences and explicit approval must be in place first. Do not routinely increase OTP during lab tests.
6. Check runtime functions and then verify the public rollback level; document the result and remaining limits.

This list describes the release procedure; it is not a completed end-user installation application. Vendor tools contain local bindings and are not suitable for public use unchanged.

## Specific RC3 Evidence and Recovery Limit

The existing RC3 UF2 was signed and transferred; a firmware readback of 1,040,384 bytes was documented as matching. The user then authorized a manual restart. The user confirmed normal operation and matching QR addresses for indices 0–4. This is user confirmation, not independent full runtime acceptance.

The last read rollback level was **E8 before this startup**. E9 has not yet been read back; the current level must not be described as confirmed E9. Once the floor has increased, an older otherwise correctly signed image may become ineligible.

With Secure Boot, debug lock, and anti-rollback enabled, BOOTSEL and a previously saved firmware artifact do not guarantee arbitrary return to older firmware. General recovery for new DIY devices remains open. Wallet recovery from a secure personal backup must be considered separately from firmware recovery. Before use with funds, verify backup, recoverability, and correct passphrase handling without revealing secrets.

See [Testing status](TESTING.md), [Security architecture](SECURITY_ARCHITECTURE.md), and [Security reports](../SECURITY.md).
