# Add these sources to one existing Secure target. Link pico_stdlib and
# hardware_spi for media/bw_sd_spi_rp2350.c separately. Never link this with
# the updater's read-only FatFs: both define disk_* and use different policy.
target_sources(${BWT_HD_TARGET} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/bw_export_fs.c"
    "${CMAKE_CURRENT_LIST_DIR}/fatfs/ff.c"
    "${CMAKE_CURRENT_LIST_DIR}/fatfs/ffunicode.c")
target_include_directories(${BWT_HD_TARGET} PRIVATE "${CMAKE_CURRENT_LIST_DIR}")
