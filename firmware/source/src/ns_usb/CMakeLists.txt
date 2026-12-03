cmake_minimum_required(VERSION 3.25)
set(PICO_PLATFORM rp2350-arm-s CACHE STRING "RP2350 ARM headers; CMSE disabled below")
set(PICO_NO_CMSE 1 CACHE BOOL "This is the Non-secure image" FORCE)
set(PICO_BOARD pico2 CACHE STRING "Header-only build; no board startup")
include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
project(bitneryvo_ns_usb C ASM)
option(BWT_NATIVE_PROTOCOL "Build isolated BNV1 request/response service" OFF)
option(BWT_PSBT_SIGNING "Build bounded BNV2 signing transport" OFF)
if(BWT_PSBT_SIGNING AND NOT BWT_NATIVE_PROTOCOL)
    message(FATAL_ERROR "PSBT transport requires native protocol")
endif()
set(CMAKE_C_STANDARD 11)
pico_sdk_init()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(TUSB "${PICO_SDK_PATH}/lib/tinyusb/src")
set(DCD "${TUSB}/portable/raspberrypi/rp2040")
set(PORT_MODE_ARGS)
if(BWT_NATIVE_PROTOCOL)
    list(APPEND PORT_MODE_ARGS --protocol)
endif()
execute_process(COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/prepare_driver.py"
    "${DCD}" "${CMAKE_CURRENT_BINARY_DIR}/port" ${PORT_MODE_ARGS} COMMAND_ERROR_IS_FATAL ANY)
add_executable(bitneryvo_ns_usb ns_usb.c
    "${TUSB}/tusb.c" "${TUSB}/common/tusb_fifo.c"
    "${TUSB}/device/usbd.c" "${TUSB}/device/usbd_control.c"
    "${TUSB}/class/cdc/cdc_device.c"
    "${CMAKE_CURRENT_BINARY_DIR}/port/dcd_rp2040.c"
    "${CMAKE_CURRENT_BINARY_DIR}/port/rp2040_usb.c")
target_include_directories(bitneryvo_ns_usb PRIVATE "${CMAKE_CURRENT_LIST_DIR}" "${TUSB}" "${DCD}")
set(NS_ABI_VERSION 1)
if(BWT_NATIVE_PROTOCOL)
    target_sources(bitneryvo_ns_usb PRIVATE ns_protocol_io.c)
    target_compile_definitions(bitneryvo_ns_usb PRIVATE BWT_NATIVE_PROTOCOL=1)
    set(NS_ABI_VERSION 2)
    if(BWT_PSBT_SIGNING)
        target_compile_definitions(bitneryvo_ns_usb PRIVATE BWT_PSBT_SIGNING=1)
        set(NS_ABI_VERSION 3)
    endif()
endif()
target_link_libraries(bitneryvo_ns_usb PRIVATE pico_base_headers hardware_structs
    hardware_sync_headers hardware_irq_headers hardware_resets_headers hardware_timer_headers gcc)
target_compile_options(bitneryvo_ns_usb PRIVATE -Os -ffreestanding -fno-builtin
    -Wall -Wextra -Werror -ffunction-sections -fdata-sections -fno-unwind-tables -fno-asynchronous-unwind-tables)
target_compile_definitions(bitneryvo_ns_usb PRIVATE NDEBUG=1 PICO_NO_FLASH=1
    CFG_TUSB_MCU=OPT_MCU_RP2040 CFG_TUSB_OS=OPT_OS_NONE CFG_TUSB_DEBUG=0)
target_link_options(bitneryvo_ns_usb PRIVATE -nostdlib
    "-T${CMAKE_CURRENT_LIST_DIR}/ns_usb.ld" -Wl,--gc-sections
    "-Wl,-Map=${CMAKE_CURRENT_BINARY_DIR}/bitneryvo_ns_usb.map")
add_custom_command(TARGET bitneryvo_ns_usb POST_BUILD
    COMMAND "${CMAKE_OBJCOPY}" -O binary "$<TARGET_FILE:bitneryvo_ns_usb>"
        "${CMAKE_CURRENT_BINARY_DIR}/bitneryvo_ns_usb.bin"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_LIST_DIR}/embed_image.py"
        "${CMAKE_CURRENT_BINARY_DIR}/bitneryvo_ns_usb.bin"
        "${CMAKE_CURRENT_BINARY_DIR}/generated" --abi-version "${NS_ABI_VERSION}")
