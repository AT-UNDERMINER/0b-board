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

# Name the computer shows for the keyboard, unless a unit in units.csv sets its own
set(DEFAULT_USB_NAME "0b-board" CACHE STRING "Default USB product name")

# USB IDs. 0xCafe is TinyUSB's test vendor ID. Once Raspberry Pi allocates a
# product ID (https://github.com/raspberrypi/usb-pid), set USB_VID to 0x2E8A
# and USB_PID to the allocated value.
set(USB_VID "0xCafe" CACHE STRING "USB vendor ID")
set(USB_PID "0x0b0b" CACHE STRING "USB product ID")

# Real unit list stays local (units.csv is git-ignored); fall back to the example
if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/units.csv)
    set(UNITS_FILE ${CMAKE_CURRENT_LIST_DIR}/units.csv)
else()
    set(UNITS_FILE ${CMAKE_CURRENT_LIST_DIR}/units.example.csv)
endif()
message(STATUS "Building units from ${UNITS_FILE}")

# One firmware image per board listed in units.csv: build/0b-board-<id>.uf2
function(add_unit id owner usb_name)
    set(target 0b-board-${id})
    add_executable(${target} main.c keymap.c usb_descriptors.c)

    pico_set_program_name(${target} "0b-board")
    pico_set_program_description(${target} "Binary keyboard for ${owner}")
    pico_set_program_version(${target} "0.1")

    target_compile_definitions(${target} PRIVATE
            OWNER_NAME="${owner}"
            USB_PRODUCT_NAME="${usb_name}"
            USB_VID=${USB_VID}
            USB_PID=${USB_PID})

    # USB is used by the keyboard, so debug printf goes to UART0 (GP0)
    pico_enable_stdio_uart(${target} 1)
    pico_enable_stdio_usb(${target} 0)

    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_LIST_DIR})
    target_link_libraries(${target}
            pico_stdlib
            pico_unique_id
            hardware_i2c
            hardware_pio
            tinyusb_device)

    pico_add_extra_outputs(${target})
endfunction()

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${UNITS_FILE})
file(STRINGS ${UNITS_FILE} unit_lines)
foreach(line IN LISTS unit_lines)
    string(STRIP "${line}" line)
    if(line STREQUAL "" OR line MATCHES "^#")
        continue()
    endif()
    string(REPLACE "," ";" fields "${line}")
    list(APPEND fields "" "")  # so a blank usb_name still gives three fields
    list(GET fields 0 id)
    list(GET fields 1 owner)
    list(GET fields 2 usb_name)
    string(STRIP "${id}" id)
    string(STRIP "${owner}" owner)
    string(STRIP "${usb_name}" usb_name)
    if(NOT id MATCHES "^[A-Za-z0-9_-]+$" OR owner STREQUAL "")
        message(FATAL_ERROR "units.csv: bad line '${line}' (need id,owner[,usb_name])")
    endif()
    if(usb_name STREQUAL "")
        set(usb_name "${DEFAULT_USB_NAME}")
    endif()
    add_unit(${id} "${owner}" "${usb_name}")
endforeach()
