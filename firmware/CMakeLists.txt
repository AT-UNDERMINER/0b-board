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

# Real unit list stays local (units.csv is git-ignored); fall back to the example
if(EXISTS ${CMAKE_CURRENT_LIST_DIR}/units.csv)
    set(UNITS_FILE ${CMAKE_CURRENT_LIST_DIR}/units.csv)
else()
    set(UNITS_FILE ${CMAKE_CURRENT_LIST_DIR}/units.example.csv)
endif()
message(STATUS "Building units from ${UNITS_FILE}")

# One firmware image per board listed in units.csv: build/0b-board-<id>.uf2
function(add_unit id owner usb_name bit_colour sent_colour)
    set(target 0b-board-${id})
    add_executable(${target} main.c keymap.c usb_descriptors.c ssd1306.c font.c leds.c)
    pico_generate_pio_header(${target} ${CMAKE_CURRENT_LIST_DIR}/sk6812.pio)

    pico_set_program_name(${target} "0b-board")
    pico_set_program_description(${target} "Binary keyboard for ${owner}")
    pico_set_program_version(${target} "0.1")

    target_compile_definitions(${target} PRIVATE
            OWNER_NAME="${owner}"
            USB_PRODUCT_NAME="${usb_name}")
    if(bit_colour)
        target_compile_definitions(${target} PRIVATE LED_BIT_COLOUR=0x${bit_colour})
    endif()
    if(sent_colour)
        target_compile_definitions(${target} PRIVATE LED_SENT_COLOUR=0x${sent_colour})
    endif()

    # USB is used by the keyboard, so debug printf goes to UART0 (GP0)
    pico_enable_stdio_uart(${target} 1)
    pico_enable_stdio_usb(${target} 0)

    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_LIST_DIR})
    target_link_libraries(${target}
            pico_stdlib
            pico_unique_id
            hardware_i2c
            hardware_pio
            hardware_clocks
            tinyusb_device)

    pico_add_extra_outputs(${target})
endfunction()

set(HEX6 "^([0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f][0-9A-Fa-f])?$")

set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS ${UNITS_FILE})
file(STRINGS ${UNITS_FILE} unit_lines)
foreach(line IN LISTS unit_lines)
    string(STRIP "${line}" line)
    if(line STREQUAL "" OR line MATCHES "^#")
        continue()
    endif()
    string(REPLACE "," ";" fields "${line}")
    list(APPEND fields "" "" "" "")  # optional fields may be left off
    set(names id owner usb_name bit_colour sent_colour)
    foreach(i RANGE 4)
        list(GET names ${i} name)
        list(GET fields ${i} value)
        string(STRIP "${value}" ${name})
    endforeach()
    if(NOT id MATCHES "^[A-Za-z0-9_-]+$" OR owner STREQUAL ""
            OR NOT bit_colour MATCHES "${HEX6}" OR NOT sent_colour MATCHES "${HEX6}")
        message(FATAL_ERROR "${UNITS_FILE}: bad line '${line}'\n"
                "Expected id,owner[,usb_name[,bit_colour[,sent_colour]]] with colours as RRGGBB")
    endif()
    string(LENGTH "${owner}" owner_len)
    if(owner_len GREATER 21)
        message(FATAL_ERROR "${UNITS_FILE}: owner '${owner}' is ${owner_len} characters; "
                "the OLED fits 21 (10 at the larger size)")
    endif()
    if(usb_name STREQUAL "")
        set(usb_name "${DEFAULT_USB_NAME}")
    endif()
    add_unit(${id} "${owner}" "${usb_name}" "${bit_colour}" "${sent_colour}")
endforeach()
