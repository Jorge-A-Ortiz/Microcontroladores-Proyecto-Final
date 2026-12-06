
# Copyright 2026 NXP
#
# SPDX-License-Identifier: BSD-3-Clause

cmake_minimum_required(VERSION 3.22.0)

cmake_path(APPEND conf_file_path ${CMAKE_CURRENT_LIST_DIR} ${board} prj.conf)
set(CONF_FILE ${conf_file_path} ${CONF_FILE})
include(${SdkRootDirPath}/cmake/extension/mcux.cmake)

project(Microcontroladores Proyecto Final LANGUAGES C CXX ASM PROJECT_BOARD_PORT_PATH ${board_root}/${board}/demo_apps/led_blinky)

include(${SdkRootDirPath}/CMakeLists.txt)


include(${board}/board_files.cmake)

mcux_add_source(
    SOURCES led_blinky.c
            led_blinky/access_lockout.c
            led_blinky/access_profiles.c
            led_blinky/code_entry.c
            led_blinky/keypad.c
            led_blinky/lcd.c
            led_blinky/potentiometer.c
            led_blinky/presence.c
            led_blinky/temperature.c
            led_blinky/threshold_filter.c
            led_blinky/stepper_motor.c
            led_blinky/ultrasonic.c
)

mcux_add_source(
    SOURCES led_blinky/peripherals.c
            led_blinky/peripherals.h
)
mcux_convert_binary(BINARY ${APPLICATION_BINARY_DIR}/${MCUX_SDK_PROJECT_NAME}.bin)
mcux_add_config_mex_path( PATH ${board} )
mcux_add_include(INCLUDES . led_blinky)

# The SDK passes its linker script path unquoted. The installed SDK can be in a directory with spaces.
if(CONFIG_TOOLCHAIN STREQUAL "armgcc")
    mcux_get_property(board_linker_script "${MCUX_SDK_PROJECT_NAME}_LINKER_PATH")
    if(board_linker_script MATCHES " ")
        string(REPLACE "-T ${board_linker_script}" "-T \"${board_linker_script}\""
               CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS}")
    endif()
endif()
