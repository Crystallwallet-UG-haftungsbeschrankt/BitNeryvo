# RC5 flash capability profile

The actual vault uses [bn_flash_profile.c](source/src/bn_flash_profile.c), its [contract](source/src/bn_flash_profile.h) and the [RP2350 adapter](source/src/bn_sfdp_rp2350.c). The adapter runs inside the existing Secure Core0, IRQ, bus-quiescence and hardware-watchdog boundary in [wallet_vault_rp2350.c](source/src/wallet_vault_rp2350.c). SFDP is public capability data, not authenticated hardware identity.

## Accepted capabilities

- Exactly 16 MiB, 3-byte-only addressing, 256-byte programming and uniform 4 KiB erase command 20h, compatible with the existing 03h/02h/20h/05h command path.
- At most 16 parameter headers, 20 BFPT DWORDs and 17 static-sector-map DWORDs. The collector performs at most four reads and captures at most 284 bytes. Each 5Ah request uses three address bytes and eight dummy clocks, with at most 128 returned bytes. These are SFDP addresses, not arbitrary flash-array dump requests.
- BFPT DWORD10 supplies erase timing and DWORD11 supplies page size/program timing when present. Eleven DWORDs suffice; sixteen are not universally required. Unsupported polling methods fail closed.
- An optional sector map must be one static map covering exactly the complete array with compatible, aligned erase regions. Dynamic detection or unknown topology is rejected.
- Switching between 3- and 4-byte array addresses is not assumed safe from SFDP alone: the reviewed ROM exit-XIP path does not establish an EX4B state. Such switchable profiles are rejected rather than changed.
- Each advertised maximum operation time must be at most 1.9 seconds beneath the unchanged 2-second hardware watchdog. The 100 ms allowance is a project software budget, not a measured universal guarantee.

Complete supported SFDP works independently of manufacturer ID. Missing or invalid SFDP never becomes acceptable merely because an ID is recognized. Contradictory present fields are never overwritten.

## Narrow legacy supplementation

For historical XMC ID `204018`, only missing timing/page fields use the established 256-byte, 400 ms erase, 3 ms page-program profile. For Puya ID `852018`, supplementation requires SFDP 1.0, exactly nine BFPT DWORDs and equality with the complete captured BFPT in [the public fixture](source/tests/sfdp/puya_fixture.h). Only then do missing fields use 256 bytes, 240 ms erase and 2.4 ms page programming. That fixture contains public flash-description bytes, no board serial, wallet data or flash-array dump.

Puya parameters come from [PY25Q128HA datasheet V2.3](https://www.puyasemi.com/download_path/%E6%95%B0%E6%8D%AE%E6%89%8B%E5%86%8C/Flash/PY25Q128HA_Datasheet_V2.3.pdf), table 5-4/page 14 (2.7–3.6 V, grades I/K), section 10.30/pages 70–71 and section 10.40/page 82. ID/SFDP does not prove a specific suffix, temperature grade or physical write acceptance.

## Portable checks and provenance

Run `python source/tests/run_tests.py` from `firmware`. The suite compiles the production collector, parser and adapter with small hardware stubs and tests 16,675 checks, including 10,000 deterministic malformed captures, valid unfamiliar manufacturer IDs, exact captured legacy bytes, contradictory tables, static/dynamic topology and fixed command framing. It performs no device operations. Compiler support follows the existing GCC/Clang/MSVC runner; the local check used MSVC.

The new implementation and fixtures use Apache-2.0; the existing project and component notices remain applicable. Format interpretation was checked against [Zephyr v4.2.0 JESD216](https://github.com/zephyrproject-rtos/zephyr/blob/v4.2.0/drivers/flash/jesd216.h), its [timing implementation](https://github.com/zephyrproject-rtos/zephyr/blob/v4.2.0/drivers/flash/jesd216.c), and [Linux v6.16 SFDP](https://github.com/torvalds/linux/blob/v6.16/drivers/mtd/spi-nor/sfdp.c). Their source files are references, not bundled dependencies of this implementation.

## Acceptance limits

The source changes neither the production trust anchor nor initial OTP policy, vault locations or Legacy PT0 layout. It does not publish an unsigned firmware binary, provisioning tool or diagnostic execution command. Host checks and successful use on an existing provisioned wallet do not establish the entire first-installation workflow on a new module. That remains separately gated, including full staged-image readback, irreversible OTP enrollment, protected cold boot and runtime checks. RC5 signed with rollback E11 can permanently advance the device's rollback floor.
