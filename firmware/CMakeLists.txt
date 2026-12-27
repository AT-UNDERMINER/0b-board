cmake_minimum_required(VERSION 3.18)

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
    add_executable(${target} main.c input.c keymap.c usb_descriptors.c ssd1306.c font.c leds.c)
    pico_generate_pio_header(${target} ${CMAKE_CURRENT_LIST_DIR}/sk6812.pio)

    pico_set_program_name(${target} "0b-board")
    pico_set_program_description(${target} "Binary keyboard, unit ${id}")
    pico_set_program_version(${target} "0.1")

    # A header rather than -D flags, which mangle accented names on Windows
    set(unit_dir ${CMAKE_CURRENT_BINARY_DIR}/units/${id})
    foreach(name owner usb_name)
        string(REPLACE "\\" "\\\\" ${name} "${${name}}")
        string(REPLACE "\"" "\\\"" ${name} "${${name}}")
    endforeach()
    set(header "#define OWNER_NAME \"${owner}\"\n#define USB_PRODUCT_NAME \"${usb_name}\"\n")
    if(bit_colour)
        string(APPEND header "#define LED_BIT_COLOUR 0x${bit_colour}\n")
    endif()
    if(sent_colour)
        string(APPEND header "#define LED_SENT_COLOUR 0x${sent_colour}\n")
    endif()
    file(CONFIGURE OUTPUT ${unit_dir}/unit.h CONTENT "${header}" @ONLY)

    # USB is used by the keyboard, so debug printf goes to UART0 (GP0)
    pico_enable_stdio_uart(${target} 1)
    pico_enable_stdio_usb(${target} 0)

    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_LIST_DIR} ${unit_dir})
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
file(STRINGS ${UNITS_FILE} unit_lines ENCODING UTF-8)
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
    # Count characters, not bytes: skip UTF-8 continuation bytes (80-BF)
    string(HEX "${owner}" owner_bytes)
    string(REGEX MATCHALL ".." owner_bytes "${owner_bytes}")
    list(FILTER owner_bytes EXCLUDE REGEX "^[89ab]")
    list(LENGTH owner_bytes owner_len)
    if(owner_len GREATER 21)
        message(FATAL_ERROR "${UNITS_FILE}: owner '${owner}' is ${owner_len} characters; "
                "the OLED fits 21 (10 at the larger size)")
    endif()
    if(usb_name STREQUAL "")
        set(usb_name "${DEFAULT_USB_NAME}")
    endif()
    add_unit(${id} "${owner}" "${usb_name}" "${bit_colour}" "${sent_colour}")
endforeach()
