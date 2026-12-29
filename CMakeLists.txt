# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD seeed_xiao_rp2040 CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(c_firmware C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# Add executable. Default name is the project name, version 0.1

add_executable(c_firmware main.cpp )

# U8g2 library
file(GLOB U8G2_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/lib/u8g2/csrc/*.c")
target_sources(c_firmware PRIVATE ${U8G2_SOURCES})
target_include_directories(c_firmware PRIVATE "${CMAKE_CURRENT_LIST_DIR}/lib/u8g2/csrc")

pico_set_program_name(c_firmware "c_firmware")
pico_set_program_version(c_firmware "0.1")

# Generate PIO header
pico_generate_pio_header(c_firmware ${CMAKE_CURRENT_LIST_DIR}/blink.pio)

# Modify the below lines to enable/disable output over UART/USB
pico_enable_stdio_uart(c_firmware 0)
pico_enable_stdio_usb(c_firmware 0)

# Add the standard library to the build
target_link_libraries(c_firmware
        pico_stdlib
        pico_multicore)

# Add the standard include files to the build
target_include_directories(c_firmware PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
)

# Add any user requested libraries
target_link_libraries(c_firmware 
        hardware_i2c
        hardware_dma
        hardware_pio
        hardware_timer
        tinyusb_device
        tinyusb_board
        )

pico_add_extra_outputs(c_firmware)

