# Notice for Use of the Windows Helper

As of 2 December 2026. The notice below is prepared for a visible dialog; this document has not added a dialog or collected user confirmation.

## Notice Text

BitNeryvo is a DIY project in development. The firmware, hardware, enclosure, and Windows helper are not approved as an independently reviewed complete system. Existing software tests and individual confirmed device functions do not replace complete security evidence.

Defects in components, random-number generation, key handling, firmware, helper software, or operation may put Bitcoin at risk or cause loss. Building or modifying the system may change its security behavior. A compromised computer, modified downloads, and physical access are additional risks. Security measures reduce risks but do not guarantee freedom from defects.

Use only hardware documented for and matching the firmware profile. Check the origin, version, signature information, and checksums of downloads. The currently documented RC3 firmware is not a universal first-time installer for factory-new boards. Provisioning and first startup may have irreversible OTP/rollback consequences and require a specifically appropriate procedure.

Keep recovery information safe, separate, and complete. Verify the intended backup and recovery process before entrusting it with funds. Seeds, private keys, PINs, and personal wallet backups must not be put into the helper or support reports. Publicly known test mnemonics must never be used for real funds. Use Testnet/Regtest for suitable tests; this does not imply that every firmware function supports those networks.

The helper receives public account data and transfers PSBT files for local signing. Check recipient, amount, and fees on the device before approval. The helper does not itself broadcast transactions to the Bitcoin network. Public account data and transaction files may still contain sensitive information about your funds and activity.

Current security information and reporting options are in [SECURITY.md](../SECURITY.md); version and update information is in [RELEASES.md](RELEASES.md). Further limitations are in [DISCLAIMER.md](../DISCLAIMER.md) and [TESTING.md](TESTING.md). Acknowledging this notice is neither a security guarantee nor a complete waiver of legal rights. Mandatory statutory rights remain unaffected.

**Proposed acknowledgement:** “I have read the notices about the development status, risks, and handling of backups.”

Proposed choices: “Continue” or “Exit”. Merely downloading does not count as documented acknowledgement. Users are not asked to declare that they have reviewed the entire source code.

## Specific Integration Point

The existing local GUI helper is at `integrations/bitneryvo-pc-helpers/app/main.py`; its entry point is `run_gui()`. It already displays notices about the local XPub/PSBT flow, but not the complete risk dialog above. Proposed integration: after creating the main window and before enabling device actions; in particular, automatic `--watch` startup (`root.after(0, start_export)`) must wait until acknowledgement. “Exit” must not start a device connection. The dialog should also later be available from a visible help entry.

This change is prepared, not implemented or tested. It requires no change to cryptography, device security, or signing approvals. The local vendor USB installer and offline signing helper are separate tools and are not generally approved customer applications ready for release unchanged.

## Data Processing in the Reviewed Helper Code

`app/controller.py` coordinates local serial reception and signing. Outputs are saved in the selected folder, by default under Downloads/BitNeryvo, in `Exporte` and `Signaturen`. Reception uses a local status file `.bitneryvo-watch-status.json`; status may include timestamps and local output paths. `app/settings.py` stores the selected output folder locally in `settings.json`. GUI errors are reduced to fixed error classes and are not emitted as complete serial contents.

The reviewed GUI/controller paths contain no telemetry transmission or central acknowledgement service. This is not an audit of all Windows or third-party programs. XPub/descriptor exports and signed PSBTs are privacy-sensitive; do not publish these files or status logs without review. This preparation introduces no new telemetry, central collection of acknowledgements, or automatic transmission.
