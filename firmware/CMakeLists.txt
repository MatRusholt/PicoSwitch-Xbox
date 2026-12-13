cmake_minimum_required(VERSION 3.13)
if(NOT PICO_BOARD STREQUAL "pico_w")
    message(FATAL_ERROR "Use -DPICO_BOARD=pico_w (RP2040)")
endif()
include("$ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake")
set(BLUEPAD32_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../.deps/bluepad32" CACHE PATH "Patched Bluepad32 checkout")
set(PICO_BTSTACK_PATH "${BLUEPAD32_ROOT}/external/btstack")
project(PicoSwitchWGA VERSION 2.1.0 LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
if(DEFINED HOST_PIOASM)
    add_executable(Pioasm IMPORTED GLOBAL)
    set_property(TARGET Pioasm PROPERTY IMPORTED_LOCATION "${HOST_PIOASM}")
    set(Pioasm_FOUND TRUE)
endif()
pico_sdk_init()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
add_custom_command(OUTPUT web.inc
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/embed.py"
            "${CMAKE_CURRENT_SOURCE_DIR}/index.html" web.inc
    DEPENDS index.html ../scripts/embed.py VERBATIM)
include_directories(include src
    ${PICO_BTSTACK_PATH}/3rd-party/bluedroid/encoder/include
    ${PICO_BTSTACK_PATH}/3rd-party/bluedroid/decoder/include)
add_subdirectory("${BLUEPAD32_ROOT}/src/components/bluepad32" libbluepad32)
add_executable(PicoSwitchWGA src/main.c src/report.c src/usb.c src/usb_descriptors.c
    src/pico_switch_platform.c src/players.c src/web.c src/dhcpserver.c web.inc)
target_include_directories(PicoSwitchWGA PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
target_link_libraries(PicoSwitchWGA pico_stdlib pico_cyw43_arch_lwip_poll pico_btstack_classic
    pico_btstack_cyw43 bluepad32 tinyusb_device tinyusb_board pico_flash pico_multicore pico_rand hardware_watchdog)
if(DEFINED HOST_PIOASM)
    set(BUS_HEADER "${CMAKE_BINARY_DIR}/pico-sdk/src/rp2_common/pico_cyw43_driver/cyw43_bus_pio_spi.pio.h")
    add_custom_target(compat_header
        COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../scripts/pio_compat.py" "${BUS_HEADER}"
        DEPENDS cyw43_driver_picow_cyw43_bus_pio_spi_pio_h VERBATIM)
    add_dependencies(bluepad32 compat_header)
    add_dependencies(PicoSwitchWGA compat_header)
endif()
pico_set_program_name(PicoSwitchWGA "PicoSwitch Xbox")
pico_set_program_version(PicoSwitchWGA "2.1.0-rc.1")
pico_enable_stdio_usb(PicoSwitchWGA 0)
pico_enable_stdio_uart(PicoSwitchWGA 0)
if(DEFINED HOST_PICOTOOL)
    pico_add_bin_output(PicoSwitchWGA)
    add_custom_command(TARGET PicoSwitchWGA POST_BUILD
        COMMAND "${HOST_PICOTOOL}" uf2 convert $<TARGET_FILE:PicoSwitchWGA> PicoSwitchWGA.uf2 --family rp2040 VERBATIM)
else()
    pico_add_extra_outputs(PicoSwitchWGA)
endif()
