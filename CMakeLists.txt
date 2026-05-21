cmake_minimum_required(VERSION 3.16)

project(linux-usb-firmware-updater
        VERSION 0.1.0
        LANGUAGES C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

find_package(PkgConfig REQUIRED)
pkg_check_modules(LIBUSB REQUIRED IMPORTED_TARGET libusb-1.0)

add_library(fw_updater_lib
    src/fw_updater.c
    src/scsi_cmd.c
    src/usb_device.c
)

target_include_directories(fw_updater_lib
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(fw_updater_lib
    PUBLIC
        PkgConfig::LIBUSB
)

target_compile_options(fw_updater_lib
    PRIVATE
        ${LIBUSB_CFLAGS_OTHER}
        -Wall
        -Wextra
        -Wpedantic
)

add_executable(usb_fw_updater src/main.c)
target_link_libraries(usb_fw_updater PRIVATE fw_updater_lib)
target_compile_options(usb_fw_updater PRIVATE -Wall -Wextra -Wpedantic)

enable_testing()

add_executable(test_scsi_cmd tests/test_scsi_cmd.c src/scsi_cmd.c)
target_include_directories(test_scsi_cmd PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_options(test_scsi_cmd PRIVATE -Wall -Wextra -Wpedantic)

add_test(NAME scsi_cmd COMMAND test_scsi_cmd)
