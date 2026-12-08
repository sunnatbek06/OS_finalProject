cmake_minimum_required(VERSION 3.20)
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)

set(PICO_BOARD pico CACHE STRING "Raspberry Pi Pico board")
if(NOT PICO_BOARD STREQUAL "pico")
    message(FATAL_ERROR "This example uses the original Pico's GPIO 25 LED and UART pinout.")
endif()
set(PICO_SDK_PATH "$ENV{PICO_SDK_PATH}" CACHE PATH "Path to the Raspberry Pi Pico SDK")
set(FREERTOS_KERNEL_PATH "$ENV{FREERTOS_KERNEL_PATH}" CACHE PATH "Path to FreeRTOS-Kernel")
if(NOT EXISTS "${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
    message(FATAL_ERROR "Set PICO_SDK_PATH to a Pico SDK checkout.")
endif()
set(rp2040_port "${FREERTOS_KERNEL_PATH}/portable/ThirdParty/GCC/RP2040")
if(NOT EXISTS "${rp2040_port}/FreeRTOS_Kernel_import.cmake")
    message(FATAL_ERROR "Set FREERTOS_KERNEL_PATH to the full FreeRTOS-Kernel checkout.")
endif()

include("${PICO_SDK_PATH}/external/pico_sdk_import.cmake")
project(spacecraft_low_level_baseline LANGUAGES C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
pico_sdk_init()
include("${rp2040_port}/FreeRTOS_Kernel_import.cmake")

add_executable(spacecraft_baseline main.c)
target_include_directories(spacecraft_baseline PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(spacecraft_baseline PRIVATE
    pico_stdlib
    hardware_gpio
    hardware_uart
    FreeRTOS-Kernel-Heap4
)
pico_enable_stdio_uart(spacecraft_baseline 1)
pico_enable_stdio_usb(spacecraft_baseline 0)
pico_add_extra_outputs(spacecraft_baseline)
