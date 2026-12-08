# Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
# SPDX-License-Identifier: Apache-2.0
cmake_minimum_required(VERSION 3.25)
set(PICO_BOARD_HEADER_DIRS "${CMAKE_CURRENT_LIST_DIR}/board")
set(PICO_BOARD bitneryvo_touch_lab CACHE STRING "Exact Waveshare RP2350B board")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "TrustZone requires ARM")
include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
project(bitneryvo_security_lab C CXX ASM)
set(CMAKE_C_STANDARD 11)
pico_sdk_init()
if(NOT BWT_DIY_CHIPID_PRODUCTION)
    message(FATAL_ERROR "Select the RC5 DIY profile with BWT_DIY_CHIPID_PRODUCTION=ON")
endif()
option(BWT_BUILD_WALLET_HD_DEV "Build volatile mainnet HD development wallet" OFF)
option(BWT_ENABLE_PERSISTENT_VAULT "Enable experimental encrypted DEV vault" OFF)
option(BWT_NATIVE_PROTOCOL "Enable separate BNV1 development protocol" OFF)
option(BWT_PSBT_SIGNING "Enable locally approved MAINNET BIP84 PSBT development signing" OFF)
if(BWT_PSBT_SIGNING AND NOT BWT_NATIVE_PROTOCOL)
    message(FATAL_ERROR "PSBT signing requires the isolated native protocol")
endif()
set(BWT_NS_IMAGE_DIR "${CMAKE_CURRENT_LIST_DIR}/build/ns-usb" CACHE PATH "Matched Nonsecure build directory")
option(BWT_RAM_BOOT_CANDIDATE "Build reversible ROM-loaded RAM candidate; NOT production enforcement" OFF)
option(BWT_DIY_RAM_TEST "Label the volatile DIY acceptance build" OFF)
option(BWT_R5_AB "Target only separately enrolled devices with the R5 recovery layout" OFF)
option(BWT_DIY_CHIPID_PRODUCTION "Isolated DIY Legacy production development profile using each board ROM chip ID" OFF)
set(BWT_BOOT_POLICY_MODE "PRESTAGE" CACHE STRING "Isolated partition policy: PRESTAGE or PRODUCTION")
set_property(CACHE BWT_BOOT_POLICY_MODE PROPERTY STRINGS PRESTAGE PRODUCTION)
if(BWT_DIY_RAM_TEST AND (NOT BWT_RAM_BOOT_CANDIDATE OR BWT_ENABLE_PERSISTENT_VAULT OR BWT_R5_AB OR NOT BWT_BOOT_POLICY_MODE STREQUAL "PRESTAGE"))
    message(FATAL_ERROR "The DIY RAM test requires volatile PRESTAGE without a persistent vault")
endif()
if(NOT BWT_BOOT_POLICY_MODE STREQUAL "PRESTAGE" AND NOT BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION")
    message(FATAL_ERROR "Unknown boot policy mode")
endif()
if(BWT_DIY_CHIPID_PRODUCTION AND
   (NOT BWT_RAM_BOOT_CANDIDATE OR NOT BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION" OR
    NOT BWT_ENABLE_PERSISTENT_VAULT OR NOT BWT_NATIVE_PROTOCOL OR NOT BWT_PSBT_SIGNING OR
    NOT BWT_EXPERIMENTAL_OWN_SHA2 OR NOT BWT_EXPERIMENTAL_OWN_KDF OR
    BWT_R5_AB OR BWT_DIY_RAM_TEST OR BWT_BUILD_WALLET_UI OR
    BWT_BUILD_WALLET_HD_DEV OR BWT_BUILD_WALLET_FLASH_DEV))
    message(FATAL_ERROR "DIY CHIPID production development requires the Legacy PT production options; PRESTAGE, R5, demo and flash profiles are forbidden")
endif()
if(NOT BWT_RAM_BOOT_CANDIDATE)
    message(FATAL_ERROR "This isolated source copy supports only the no_flash policy candidate")
endif()
option(BWT_EXPERIMENTAL_OWN_SHA2 "Use experimental BitNeryvo SHA2 in the HD development target only" OFF)
option(BWT_EXPERIMENTAL_OWN_KDF "Use experimental BitNeryvo HMAC/PBKDF2/DRBG in the HD development target" OFF)
if(BWT_EXPERIMENTAL_OWN_KDF AND NOT BWT_EXPERIMENTAL_OWN_SHA2)
    message(FATAL_ERROR "Own HMAC/PBKDF2/DRBG requires the explicit own SHA2 backend")
endif()
if(BWT_EXPERIMENTAL_OWN_SHA2 AND NOT (BWT_BUILD_WALLET_HD_DEV OR BWT_RAM_BOOT_CANDIDATE))
    message(FATAL_ERROR "Own SHA2 requires an explicit HD development target")
endif()
if(BWT_BUILD_WALLET_HD_DEV OR BWT_RAM_BOOT_CANDIDATE)
    set(BWT_HD_SHA2_SOURCES vendor/trezor-crypto/sha2.c)
    set(BWT_HD_KDF_SOURCES vendor/trezor-crypto/hmac.c vendor/trezor-crypto/pbkdf2.c
        vendor/trezor-crypto/hmac_drbg.c)
    if(BWT_EXPERIMENTAL_OWN_SHA2)
        set(BWT_HD_SHA2_SOURCES src/crypto/bn_sha2.c src/crypto/trezor_sha2_bridge.c)
        # Match the independently tested optimized SHA2 implementation; leave
        # all existing crypto, vault and UI compilation settings untouched.
        set_source_files_properties(${BWT_HD_SHA2_SOURCES} PROPERTIES COMPILE_OPTIONS "-O2")
        message(STATUS "EXPERIMENTAL: BitNeryvo SHA2; other Trezor Crypto modules remain")
    endif()
    if(BWT_EXPERIMENTAL_OWN_KDF)
        set(BWT_HD_KDF_SOURCES src/crypto/bn_hmac.c src/crypto/bn_pbkdf2.c
            src/crypto/bn_hmac_drbg.c src/crypto/trezor_mac_kdf_bridge.c)
        set_source_files_properties(${BWT_HD_KDF_SOURCES} PROPERTIES COMPILE_OPTIONS "-O2")
    # The ABI copy wrappers use -Os; the cryptographic loops remain at -O2.
    # This preserves the existing 8 KiB Secure reserve and is tested on ARM.
    set_source_files_properties(src/crypto/trezor_mac_kdf_bridge.c PROPERTIES COMPILE_OPTIONS "-Os")
        message(STATUS "EXPERIMENTAL: BitNeryvo HMAC/PBKDF2/DRBG; other Trezor Crypto modules remain")
    endif()
    set(BWT_HD_TARGET bitneryvo_wallet_hd_dev)
    set(BWT_HD_BIP39 vendor/trezor-crypto/bip39.c vendor/trezor-crypto/bip39_english.c)
    if(BWT_RAM_BOOT_CANDIDATE)
        if(BWT_BUILD_WALLET_HD_DEV)
            message(FATAL_ERROR "Use a separate build directory for the RAM boot candidate")
        endif()
        set(BWT_HD_TARGET bitneryvo_wallet_ram_candidate)
        if(BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION")
            set(BWT_HD_BIP39 vendor/trezor-crypto/port/bip39_release.c)
        endif()
    endif()
    add_executable(${BWT_HD_TARGET}
        src/wallet_hd_main.c src/wallet_hd_ui.c src/wallet_session.c
        vendor/nayuki-qrcodegen/qrcodegen.c
        src/wallet_address_qr.c
        src/wallet_core.c src/wallet_platform.c src/wallet_bip39.c src/wallet_hd.c
        src/wallet_entropy.c src/wallet_entropy_rp2350.c src/wallet_blinding.c
        src/wallet_diagnostics.c src/audio/audio_lab.c
        src/bw_firmware_check.c src/ns_usb/tz_usb.c src/ns_usb/secure_usb.c
        "${BWT_NS_IMAGE_DIR}/generated/ns_usb_image.c"
        board/bw_board.c board/bw_framebuffer.c tests/test_wallet_core.c
        ${BWT_HD_BIP39}
        ${BWT_HD_SHA2_SOURCES} ${BWT_HD_KDF_SOURCES}
        vendor/trezor-crypto/memzero.c vendor/trezor-crypto/consteq.c
        vendor/trezor-crypto/bip32.c vendor/trezor-crypto/bignum.c
        vendor/trezor-crypto/ecdsa.c vendor/trezor-crypto/curves.c
        vendor/trezor-crypto/secp256k1.c vendor/trezor-crypto/nist256p1.c
        vendor/trezor-crypto/base58.c vendor/trezor-crypto/address.c
        vendor/trezor-crypto/segwit_addr.c vendor/trezor-crypto/ripemd160.c
        vendor/trezor-crypto/port/hasher_bitcoin.c)
    target_include_directories(${BWT_HD_TARGET} PRIVATE src src/audio board vendor/trezor-crypto
        src/ns_usb "${BWT_NS_IMAGE_DIR}/generated")
    if(BWT_DIY_RAM_TEST)
        set_property(SOURCE src/wallet_hd_ui.c APPEND PROPERTY COMPILE_DEFINITIONS BWT_DIY_RAM_TEST=1)
    endif()
    if(BWT_DIY_CHIPID_PRODUCTION)
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_DIY_CHIPID_PRODUCTION=1)
    endif()
    if(BWT_NATIVE_PROTOCOL)
        target_sources(${BWT_HD_TARGET} PRIVATE src/wallet_protocol.c)
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_NATIVE_PROTOCOL=1)
    endif()
    if(BWT_PSBT_SIGNING)
        target_sources(${BWT_HD_TARGET} PRIVATE src/wallet_psbt_review.c
            src/wallet_signing.c src/wallet_sign_transport.c vendor/trezor-crypto/rfc6979.c)
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_PSBT_SIGNING=1)
        # Bounded public parser/transport and review UI are size-optimized to
        # retain the existing 8KiB Secure reserve; crypto/vault flags unchanged.
        set_source_files_properties(src/wallet_psbt_review.c src/wallet_signing.c
            src/wallet_sign_transport.c src/wallet_hd_ui.c src/wallet_hd_main.c
            vendor/nayuki-qrcodegen/qrcodegen.c
            src/wallet_session.c src/wallet_hd.c src/wallet_protocol.c
            src/ns_usb/secure_usb.c src/wallet_core.c tests/test_wallet_core.c
            PROPERTIES COMPILE_OPTIONS "-Os")
        # This profile executes from SRAM. Optimize the persistent-vault state
        # machines and display drivers for size to retain the linker-enforced
        # secure heap and stack reserves with the optional V2 record.
        set_source_files_properties(src/wallet_storage.c src/wallet_vault.c
            src/wallet_vault_rp2350.c board/bw_board.c board/bw_framebuffer.c
            PROPERTIES COMPILE_OPTIONS "-Os")
        # The SDK startup, runtime, and peripheral support are linked into the
        # same RAM image. Keep source-specific crypto optimization settings.
        target_compile_options(${BWT_HD_TARGET} PRIVATE -Os)
    endif()
    # Upstream assertions also check enum lower bounds. ARM's unsigned enum
    # representation makes those bounds tautological; keep the assertions and
    # upstream source intact, and suppress only this vendor-file warning.
    set_property(SOURCE vendor/nayuki-qrcodegen/qrcodegen.c APPEND PROPERTY
        COMPILE_OPTIONS "-Wno-type-limits")
    # Specialize only the bounded public-address encoder and its vendor code.
    # All cryptographic, guard, UI and storage compiler settings stay unchanged.
    set_property(SOURCE vendor/nayuki-qrcodegen/qrcodegen.c src/wallet_address_qr.c
        APPEND PROPERTY COMPILE_OPTIONS "-Os" "-flto")
    # Keep source paths embedded by assertions independent of the extraction directory.
    get_filename_component(BWT_SD_EXPORT_ROOT "${CMAKE_CURRENT_LIST_DIR}/../sd-export" ABSOLUTE)
    file(TO_NATIVE_PATH "${CMAKE_CURRENT_BINARY_DIR}" BWT_NATIVE_BINARY_DIR)
    # LTO emits one artificial compilation unit at link time; map its cwd too.
    target_link_options(${BWT_HD_TARGET} PRIVATE
        "-fdebug-prefix-map=${BWT_NATIVE_BINARY_DIR}=build")
    target_compile_options(${BWT_HD_TARGET} PRIVATE
        "-ffile-prefix-map=${CMAKE_CURRENT_LIST_DIR}=wallet"
        "-ffile-prefix-map=${PICO_SDK_PATH}=pico-sdk"
        "-ffile-prefix-map=${CMAKE_CURRENT_BINARY_DIR}=build"
        "-fdebug-prefix-map=${BWT_NATIVE_BINARY_DIR}=build"
        "-fdebug-prefix-map=${BWT_SD_EXPORT_ROOT}=sd-export"
        -Wall -Wextra -Werror -Wshadow -fstack-usage)
    if(BWT_NS_IMAGE_DIR)
        target_compile_options(${BWT_HD_TARGET} PRIVATE
            "-fdebug-prefix-map=${BWT_NS_IMAGE_DIR}=ns-build")
    endif()
    if(PICO_TOOLCHAIN_PATH)
        file(TO_CMAKE_PATH "${PICO_TOOLCHAIN_PATH}" BWT_CANONICAL_TOOLCHAIN_PATH)
        target_compile_options(${BWT_HD_TARGET} PRIVATE
            "-fdebug-prefix-map=${BWT_CANONICAL_TOOLCHAIN_PATH}=arm-toolchain")
    endif()
    target_compile_definitions(${BWT_HD_TARGET} PRIVATE
        BWT_TEST_ONLY=1 BWT_HD_DEMO=1 BWT_UI_FRAMEBUFFER=1 BWT_NS_USB=1
        USE_BIP39_CACHE=0 USE_BIP32_CACHE=0 USE_PRECOMPUTED_CP=0
        USE_BIP32_25519_CURVES=0 USE_KECCAK=1 USE_ETHEREUM=0 USE_NEM=0
        USE_CARDANO=0 PICO_STACK_SIZE=0x4000
        # No floating-point formatting in the HD target. Bitcoin amounts use
        # integer arithmetic; retain the 64-bit integer formatter and RAM guard.
        PICO_PRINTF_SUPPORT_FLOAT=0 PICO_PRINTF_SUPPORT_EXPONENTIAL=0
        PICO_PRINTF_SUPPORT_LONG_LONG=1)
    target_link_libraries(${BWT_HD_TARGET} PRIVATE
        pico_stdlib hardware_spi hardware_i2c hardware_pio hardware_clocks cmsis_core)
    pico_generate_pio_header(${BWT_HD_TARGET} "${CMAKE_CURRENT_LIST_DIR}/src/audio/audio_lab.pio")
    if(BWT_ENABLE_PERSISTENT_VAULT)
        target_sources(${BWT_HD_TARGET} PRIVATE
            src/wallet_storage.c src/wallet_vault.c src/wallet_vault_rp2350.c
            src/bn_flash_profile.c src/bn_sfdp_rp2350.c
            src/attempt_lock/bw_attempt.c
            vendor/trezor-crypto/chacha20poly1305/chacha_merged.c
            vendor/trezor-crypto/chacha20poly1305/poly1305-donna.c
            vendor/trezor-crypto/chacha20poly1305/rfc7539.c)
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_PERSISTENT_VAULT=1)
        target_link_libraries(${BWT_HD_TARGET} PRIVATE hardware_flash hardware_watchdog)
    endif()
    pico_enable_stdio_usb(${BWT_HD_TARGET} 0)
    pico_enable_stdio_uart(${BWT_HD_TARGET} 0)
    if(BWT_RAM_BOOT_CANDIDATE AND BWT_ENABLE_PERSISTENT_VAULT AND BWT_NATIVE_PROTOCOL
       AND BWT_PSBT_SIGNING AND BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION" AND NOT BWT_R5_AB)
        set(sd_export_dir "${CMAKE_CURRENT_LIST_DIR}/../sd-export")
        target_sources(${BWT_HD_TARGET} PRIVATE
            "${sd_export_dir}/sparrow_files.c"
            "${sd_export_dir}/card_export.c"
            "${sd_export_dir}/media/bw_sd_spi_rp2350.c")
        target_include_directories(${BWT_HD_TARGET} PRIVATE "${sd_export_dir}")
        include("${sd_export_dir}/fs/sources.cmake")
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_SD_PUBLIC_EXPORT=1)
    endif()
    if(BWT_RAM_BOOT_CANDIDATE)
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_RAM_BOOT_CANDIDATE=1
            PICO_RUNTIME_NO_INIT_INSTALL_RAM_VECTOR_TABLE=1
            PICO_RUNTIME_SKIP_INIT_INSTALL_RAM_VECTOR_TABLE=1)
        target_sources(${BWT_HD_TARGET} PRIVATE linker/ram_secure/runtime_vectors.c)
        target_sources(${BWT_HD_TARGET} PRIVATE src/boot_policy.c src/boot_policy_rp2350.c
            src/glitch_guard.c src/glitch_guard_rp2350.c)
        target_link_libraries(${BWT_HD_TARGET} PRIVATE hardware_xip_cache)
        if(BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION")
            target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_BOOT_POLICY_PRODUCTION=1 PICO_USE_STACK_GUARDS=1)
        else()
            target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_BOOT_POLICY_PRODUCTION=0)
        endif()
        target_compile_options(${BWT_HD_TARGET} PRIVATE -Os)
        pico_set_binary_type(${BWT_HD_TARGET} no_flash)
        pico_set_linker_script(${BWT_HD_TARGET} "${CMAKE_CURRENT_LIST_DIR}/linker/ram_secure/memmap.ld")
        pico_add_linker_script_override_path(${BWT_HD_TARGET}
            "${CMAKE_CURRENT_LIST_DIR}/linker/ram_secure" FILES section_no_flash_text.incl section_extra_post_text.incl section_extra_post_scratch.incl)
        # Distinct build products. A legacy image must never land in recovery A.
        if(BWT_R5_AB)
            if(NOT BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION" OR NOT BWT_ENABLE_PERSISTENT_VAULT OR NOT BWT_PSBT_SIGNING OR NOT BWT_NATIVE_PROTOCOL)
                message(FATAL_ERROR "R5 A/B requires enforced boot policy and verified vault geometry")
            endif()
            target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_R5_AB=1)
            target_sources(${BWT_HD_TARGET} PRIVATE linker/ram_secure/r5_entry.S)
            target_sources(${BWT_HD_TARGET} PRIVATE src/wallet_trial_confirm.c
                ../sd-update/handoff-confirm/bw_confirm_response.c)
            if(NOT BWT_EXPERIMENTAL_OWN_SHA2)
                target_sources(${BWT_HD_TARGET} PRIVATE ../sd-update/c-core/bn_sha2.c)
            endif()
            target_link_options(${BWT_HD_TARGET} PRIVATE "-Wl,--undefined=bw_r5_enter")
            target_include_directories(${BWT_HD_TARGET} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/../sd-update/layout")
            pico_package_uf2_output(${BWT_HD_TARGET} 0x10100000)
        else()
            pico_package_uf2_output(${BWT_HD_TARGET} 0x10002000)
        endif()
        # Preserve the linker output before SDK picotool adds its unsigned
        # LOAD_MAP. Signing review may inspect both representations.
        add_custom_command(TARGET ${BWT_HD_TARGET} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:${BWT_HD_TARGET}>"
                "${CMAKE_CURRENT_BINARY_DIR}/bitneryvo_wallet_ram_candidate.raw.elf"
            VERBATIM)
    else()
        target_compile_definitions(${BWT_HD_TARGET} PRIVATE BWT_DEV_FLASH=1)
        pico_set_binary_type(${BWT_HD_TARGET} copy_to_ram)
        pico_set_linker_script(${BWT_HD_TARGET} "${CMAKE_CURRENT_LIST_DIR}/linker/memmap_hd_dev.ld")
        pico_add_linker_script_override_path(${BWT_HD_TARGET}
            "${CMAKE_CURRENT_LIST_DIR}/linker/hd_dev" FILES section_extra_post_scratch.incl)
    endif()
    if(BWT_DIY_CHIPID_PRODUCTION)
        pico_set_program_name(${BWT_HD_TARGET} "BitNeryvo DIY Chip-ID RC5 DEV")
        pico_set_program_version(${BWT_HD_TARGET} "1.2.3-rc5-diy-dev")
    elseif(BWT_RAM_BOOT_CANDIDATE AND BWT_ENABLE_PERSISTENT_VAULT AND BWT_NATIVE_PROTOCOL AND BWT_PSBT_SIGNING AND BWT_BOOT_POLICY_MODE STREQUAL "PRODUCTION" AND NOT BWT_R5_AB)
        pico_set_program_name(${BWT_HD_TARGET} "BitNeryvo Wallet")
        # Copyright 2026 Crystallwallet UG (haftungsbeschränkt) · TEDDYSOLUTIONS
        # SPDX-License-Identifier: Apache-2.0
        pico_set_program_version(${BWT_HD_TARGET} "1.2.3-rc3")
    elseif(BWT_ENABLE_PERSISTENT_VAULT)
        pico_set_program_name(${BWT_HD_TARGET} "BitNeryvo MAINNET HD - PASSPHRASE DEV VAULT")
        pico_set_program_version(${BWT_HD_TARGET} "0.5.0-vault-dev")
    else()
        if(BWT_DIY_RAM_TEST)
            pico_set_program_name(${BWT_HD_TARGET} "BitNeryvo DIY RAM-Test")
            pico_set_program_version(${BWT_HD_TARGET} "1.2.3-rc3-ram")
        else()
            pico_set_program_name(${BWT_HD_TARGET} "BitNeryvo MAINNET HD - VOLATILE DEVELOPMENT")
            pico_set_program_version(${BWT_HD_TARGET} "0.4.0-hd-dev")
        endif()
    endif()
    pico_add_extra_outputs(${BWT_HD_TARGET})
endif()
