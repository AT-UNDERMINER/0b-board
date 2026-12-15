cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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
set(PICO_BOARD pico CACHE STRING "Board type")

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(0b-board C CXX ASM)

pico_sdk_init()

# Per-unit personalisation: cmake -DOWNER="Dr Example" ..
set(OWNER "0b-board" CACHE STRING "Name shown on the boot screen")

add_executable(0b-board main.c)

pico_set_program_name(0b-board "0b-board")
pico_set_program_version(0b-board "0.1")

target_compile_definitions(0b-board PRIVATE OWNER_NAME="${OWNER}")

# USB is reserved for the HID keyboard, so debug printf goes to UART0 (GP0)
pico_enable_stdio_uart(0b-board 1)
pico_enable_stdio_usb(0b-board 0)

target_include_directories(0b-board PRIVATE ${CMAKE_CURRENT_LIST_DIR})

target_link_libraries(0b-board
        pico_stdlib
        hardware_i2c
        hardware_pio
        )

pico_add_extra_outputs(0b-board)
