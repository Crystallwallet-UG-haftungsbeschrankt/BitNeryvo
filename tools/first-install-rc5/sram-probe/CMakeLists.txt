cmake_minimum_required(VERSION 3.13)
set(PICO_BOARD_HEADER_DIRS "${CMAKE_CURRENT_LIST_DIR}/board")
set(PICO_BOARD identity_probe CACHE STRING "Exact RP2350B")
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "Secure ARM")
include("$ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake")
project(preotp_cdc_diagnostic C CXX ASM)
pico_sdk_init()
set(profile_dir "${CMAKE_CURRENT_LIST_DIR}/profile")
add_executable(identity_probe diagnostic.c "${profile_dir}/bn_flash_profile.c" "${profile_dir}/bn_sfdp_rp2350.c")
target_include_directories(identity_probe PRIVATE "${profile_dir}")
pico_set_binary_type(identity_probe no_flash)
target_compile_definitions(identity_probe PRIVATE
  PICO_STACK_SIZE=4096
  PICO_ENABLE_USB_RESET_VIA_BAUD_RATE=0
  PICO_ENABLE_USB_RESET_VIA_VENDOR_INTERFACE=0
  PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=0
  PICO_STDIO_USB_STDOUT_TIMEOUT_US=250000
  PICO_STDIO_USB_DEFAULT_CRLF=0
  PICO_STDIO_DEFAULT_CRLF=0)
target_compile_options(identity_probe PRIVATE -mcmse -Wall -Wextra -Werror)
target_link_libraries(identity_probe pico_stdlib hardware_flash pico_stdio_usb)
pico_enable_stdio_uart(identity_probe 0)
pico_enable_stdio_usb(identity_probe 1)
pico_set_program_name(identity_probe "BitNeryvo SFDP compatibility probe")
pico_add_extra_outputs(identity_probe)
