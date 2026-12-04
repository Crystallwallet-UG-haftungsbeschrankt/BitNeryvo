#ifndef PREOTP_RECOVERY_BOARD_H
#define PREOTP_RECOVERY_BOARD_H
pico_board_cmake_set(PICO_PLATFORM, rp2350)
#define PICO_RP2350A 0
#define PICO_RP2350_A2_SUPPORTED 0
#define PICO_FLASH_SIZE_BYTES (16 * 1024 * 1024)
pico_board_cmake_set_default(PICO_FLASH_SIZE_BYTES, (16 * 1024 * 1024))
#endif
